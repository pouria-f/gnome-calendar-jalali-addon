#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$(realpath "$0")")"

APP_ID="org.gnome.Calendar"
APP_BIN="/usr/bin/gnome-calendar"

DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}"
INSTALL_DIR="$DATA_HOME/gnome-calendar-jalali"

DESKTOP_SRC="/usr/share/applications/$APP_ID.desktop"
DESKTOP_DST="$DATA_HOME/applications/$APP_ID.desktop"

DBUS_SRC="/usr/share/dbus-1/services/$APP_ID.service"
DBUS_DST="$DATA_HOME/dbus-1/services/$APP_ID.service"

LOADER="$INSTALL_DIR/loader.sh"

echo "========================================"
echo " GNOME Calendar Jalali Add-on Installer"
echo "========================================"

# Check operating environment
if [[ ! -x "$APP_BIN" ]]; then
    echo "Error: Native GNOME Calendar is not installed."
    exit 1
fi

if [[ ! -f "$DESKTOP_SRC" || ! -f "$DBUS_SRC" ]]; then
    echo "Error: Original activation files not found."
    exit 1
fi

# Check tested application version
VERSION=$(dpkg-query -W -f='${Version}' gnome-calendar)

echo "GNOME Calendar version: $VERSION"

if [[ "$VERSION" != "50.0-1" ]]; then
    echo "Warning: This version has not been verified."
    read -r -p "Continue anyway? [y/N] " ANSWER
    [[ "$ANSWER" =~ ^[Yy]$ ]] || exit 1
fi

# Check dependencies
if ! command -v gcc >/dev/null ||
   ! command -v make >/dev/null ||
   ! command -v pkg-config >/dev/null ||
   ! pkg-config --exists gtk4 icu-i18n; then

    echo "Build dependencies are missing."

    read -r -p "Install dependencies using APT? [y/N] " ANSWER
    [[ "$ANSWER" =~ ^[Yy]$ ]] || exit 1

    sudo apt update
    sudo apt install build-essential pkg-config \
        libgtk-4-dev libicu-dev
fi

# Prepare temporary configuration files
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT

sed "s|^Exec=gnome-calendar|Exec=$LOADER|" \
    "$DESKTOP_SRC" > "$TMP_DIR/calendar.desktop"

sed "s|^Exec=/usr/bin/gnome-calendar|Exec=$LOADER|" \
    "$DBUS_SRC" > "$TMP_DIR/calendar.service"

# Verify that the expected substitutions succeeded
grep -Fq "Exec=$LOADER" "$TMP_DIR/calendar.desktop"
grep -Fq "Exec=$LOADER" "$TMP_DIR/calendar.service"

# Protect existing user configurations
check_override() {
    local target="$1"
    local generated="$2"
    local previous="$3"

    if [[ -e "$target" ]]; then
        if cmp -s "$target" "$generated"; then
            return
        fi

        if [[ -f "$previous" ]] &&
           cmp -s "$target" "$previous"; then
            return
        fi

        echo "Error: Unrecognized existing configuration:"
        echo "$target"
        echo "Installation aborted to protect your files."
        exit 1
    fi
}

check_override "$DESKTOP_DST" \
    "$TMP_DIR/calendar.desktop" \
    "$INSTALL_DIR/installed.desktop"

check_override "$DBUS_DST" \
    "$TMP_DIR/calendar.service" \
    "$INSTALL_DIR/installed.service"

# Compile
echo "Compiling add-on..."
make -B

# Create installation directories
mkdir -p "$INSTALL_DIR"
mkdir -p "$(dirname "$DESKTOP_DST")"
mkdir -p "$(dirname "$DBUS_DST")"

# Install shared library
install -m 755 libjalali-addon.so \
    "$INSTALL_DIR/libjalali-addon.so.new"

mv -f "$INSTALL_DIR/libjalali-addon.so.new" \
    "$INSTALL_DIR/libjalali-addon.so"

# Create loader
cat > "$LOADER" <<'LOADER_EOF'
#!/bin/sh

ADDON="${XDG_DATA_HOME:-$HOME/.local/share}/gnome-calendar-jalali/libjalali-addon.so"

if [ -r "$ADDON" ]; then
    export LD_PRELOAD="$ADDON${LD_PRELOAD:+:$LD_PRELOAD}"
fi

exec /usr/bin/gnome-calendar "$@"
LOADER_EOF

chmod 755 "$LOADER"

# Install activation overrides
install -m 644 "$TMP_DIR/calendar.desktop" "$DESKTOP_DST"
install -m 644 "$TMP_DIR/calendar.service" "$DBUS_DST"

# Record installed configurations for safe uninstallation
cp "$DESKTOP_DST" "$INSTALL_DIR/installed.desktop"
cp "$DBUS_DST" "$INSTALL_DIR/installed.service"

# Refresh desktop configuration
if command -v update-desktop-database >/dev/null; then
    update-desktop-database "$DATA_HOME/applications"
fi

# Refresh D-Bus configuration
if ! gdbus call --session \
    --dest org.freedesktop.DBus \
    --object-path /org/freedesktop/DBus \
    --method org.freedesktop.DBus.ReloadConfig >/dev/null; then

    echo "Warning: D-Bus reload failed."
    echo "Log out and log back in."
fi

echo
echo "Installation completed successfully."

if pgrep -x gnome-calendar >/dev/null; then
    echo "Stopping GNOME Calendar..."
    pkill -TERM -x gnome-calendar || true
fi

echo "You can now open GNOME Calendar normally."
