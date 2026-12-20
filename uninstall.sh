#!/usr/bin/env bash

set -euo pipefail

APP_ID="org.gnome.Calendar"

DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}"
INSTALL_DIR="$DATA_HOME/gnome-calendar-jalali"

DESKTOP_DST="$DATA_HOME/applications/$APP_ID.desktop"
DBUS_DST="$DATA_HOME/dbus-1/services/$APP_ID.service"

echo "=========================================="
echo " GNOME Calendar Jalali Add-on Uninstaller"
echo "=========================================="

# Verify ownership before removing configurations
check_file() {
    local target="$1"
    local reference="$2"

    if [[ -e "$target" ]]; then
        if [[ ! -f "$reference" ]] ||
           ! cmp -s "$target" "$reference"; then

            echo "Error: Configuration has been modified:"
            echo "$target"
            echo "Uninstallation aborted to protect your files."
            exit 1
        fi
    fi
}

check_file "$DESKTOP_DST" "$INSTALL_DIR/installed.desktop"
check_file "$DBUS_DST" "$INSTALL_DIR/installed.service"

# Remove activation overrides
rm -f "$DESKTOP_DST"
rm -f "$DBUS_DST"

# Remove add-on files
rm -f "$INSTALL_DIR/libjalali-addon.so"
rm -f "$INSTALL_DIR/loader.sh"
rm -f "$INSTALL_DIR/installed.desktop"
rm -f "$INSTALL_DIR/installed.service"

rmdir "$INSTALL_DIR" 2>/dev/null || true

# Refresh desktop configuration
if command -v update-desktop-database >/dev/null; then
    update-desktop-database "$DATA_HOME/applications"
fi

# Refresh D-Bus configuration
if ! gdbus call --session \
    --dest org.freedesktop.DBus \
    --object-path /org/freedesktop/DBus \
    --method org.freedesktop.DBus.ReloadConfig >/dev/null; then

    echo "Warning: Log out and log back in."
fi

echo
echo "Add-on uninstalled successfully."
echo "The original GNOME Calendar configuration is restored."

if pgrep -x gnome-calendar >/dev/null; then
    echo "Stopping GNOME Calendar..."
    pkill -TERM -x gnome-calendar || true
fi

echo "You can now open GNOME Calendar normally."
