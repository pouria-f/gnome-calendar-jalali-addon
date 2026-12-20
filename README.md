# GNOME Calendar Jalali Add-on

A lightweight, unofficial add-on that displays Persian
(Jalali / Solar Hijri) dates alongside Gregorian dates
inside the native GNOME Calendar application.

## Features

- Persian dates alongside Gregorian dates.
- Persian numerals and month names.
- Automatic loading through normal application activation.
- Integration with the GNOME top-bar calendar launcher.
- Event-driven updates without recurring polling.
- No additional background process.
- No modifications to the original application executable.
- User-level installation.
- One-command installation and uninstallation.

## Tested environment

| Component | Version |
|---|---|
| Operating system | Ubuntu 26.04.1 LTS |
| Architecture | x86-64 |
| GNOME Shell | 50.1 |
| GNOME Calendar | 50.0-1 |
| GTK | 4.22.4 |
| ICU | 78.2 |
| GCC | 15.2.0 |
| Display server | Wayland |

Other versions and architectures have not been verified.

## Installation

Run from the project directory:

    ./install.sh

The installer checks dependencies, compiles the add-on,
installs the shared library, and configures user-level
desktop and D-Bus activation overrides.

Missing build dependencies can be installed through APT
with the user's permission.

After installation, open GNOME Calendar normally.

## Uninstallation

    ./uninstall.sh

The uninstaller removes the add-on and its activation
overrides, restoring the original application behavior.

## Updating

Run the installer again:

    ./install.sh

## Important

Save any unsaved calendar events before installing,
updating, or uninstalling.

Both scripts automatically terminate the running
GNOME Calendar process.

## Manual compilation

    make

Remove the compiled build artifact:

    make clean

## Architecture

    GNOME Shell / Application Launcher
                    |
                    v
        Desktop / D-Bus Override
                    |
                    v
                loader.sh
                    |
                    v
                LD_PRELOAD
                    |
                    v
         Original GNOME Calendar
                    +
            Jalali Shared Library
                    |
                    v
          Event-driven GTK Updates
                    |
                    v
            ICU Persian Calendar

The add-on is implemented in C and uses GTK4, GLib,
ICU, and dynamic symbol resolution.

## Performance


- Idle Calendar CPU usage: approximately 0%.
- Compiled shared library: approximately 24 KiB.
- No additional background process.
- No recurring polling timer.

CPU measurements represent the entire Calendar process,
not the isolated overhead of the add-on.

## Limitations

This is not an official GNOME Calendar extension.

The implementation relies on internal GNOME Calendar
symbols and GTK widget structures.

Future application updates may require compatibility
changes.

Launching /usr/bin/gnome-calendar directly bypasses
the add-on unless LD_PRELOAD is explicitly configured.

The add-on adds visual Jalali date labels. It does not
replace the application's Gregorian calendar model.

## Disclaimer

This project is independent of the GNOME project.

## License

This project is licensed under the GNU General Public
License, version 3 (GPL-3.0-only).

See the LICENSE file for details.
