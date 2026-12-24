# MoonHalo for KDE Plasma 6

**English** · [Deutsch](README.de.md) · [GPL-3.0-or-later](#license)

Control the **rear ring light on a BenQ RD280U** from the Plasma system tray. Turn the light on or off, adjust its brightness and color temperature, or switch between a 270° arc and a full 360° ring.

<img src="docs/moonhalo-en.png" width="378" alt="MoonHalo controls in English with brightness at 8, color temperature at 3 and the full ring selected">

MoonHalo is an independent desktop app written in C++20 with Qt 6 Widgets and KDE Frameworks 6. It runs `ddcutil` over DDC/CI and only controls the rear light. Screen brightness, picture colors, inputs and KVM settings stay untouched.

## Install on Fedora

Tested on Fedora 45 with Plasma 6 on Wayland and ddcutil 3.0.2. The app matches the exact EDID model **BenQ RD280U** from manufacturer **BNQ**. RD280UA and RD280UG are excluded.

### Install the RPM

**[Download MoonHalo v1.2.0 for Fedora 45 (x86_64)](https://github.com/DIYLAB-DE/MoonHalo/releases/download/v1.2.0/moonhalo-1.2.0-1.fc45.x86_64.rpm)**

The RPM is unsigned. You can check its SHA-256 checksum against the one in the [release notes](https://github.com/DIYLAB-DE/MoonHalo/releases/tag/v1.2.0).

Run this command in the folder where you saved the RPM.

```bash
sudo dnf install ./moonhalo-1.2.0-1.fc45.x86_64.rpm
```

DNF installs any missing dependencies, including `ddcutil`. Launch **MoonHalo** from the Plasma application menu, then click the ring icon in the system tray.

### Build from source instead

Install the build dependencies with your package manager.

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qttools-devel \
  qt6-qtsvg qt6-qttranslations kf6-kstatusnotifieritem-devel kf6-kdbusaddons-devel ddcutil
```

Download the source with **Code → Download ZIP** and extract it. Open a terminal in the extracted folder to build and install MoonHalo for your account. For an update, first choose **Quit** in the tray menu.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix "$HOME/.local"
"$HOME/.local/bin/moonhalo" --show
```

For the Plasma launcher and shortcuts, include `~/.local/bin` in your session's `PATH`.

## Daily use

Click the ring in the system tray to open the panel. Right-click for **Turn on**, **Turn off** or **Quit**. Escape closes the panel and keeps MoonHalo in the tray.

- Brightness ranges from **1 to 10**. Color temperature ranges from **1 to 7**, with higher levels giving cooler light. The light must be on to switch between **270°** and **360°**.
- MoonHalo follows the light or dark KDE color scheme. It uses German when German is the primary system language and English otherwise.
- MoonHalo detects the monitor automatically. Opening the panel reads the current values, including changes made on another computer. Startup, wake and reconnection leave the light unchanged.

You can also assign `moonhalo --show`, `moonhalo --on` and `moonhalo --off` to keyboard shortcuts in Plasma.

## If a control is unavailable

Connect a single RD280U and enable DDC/CI in its menu. With multiple matching monitors, MoonHalo sends no commands. A check mark shows a confirmed state. **Last sent** means the command succeeded without a confirmed reading. When the monitor is identified, **On** and **Off** work even if a reading fails.

MoonHalo checks the monitor before writing and reads both levels before changing either one. If a value is missing or out of range, the affected controls stay disabled. Check the connection and reopen the panel. For troubleshooting, run `LC_ALL=C ddcutil detect --terse` as your regular user. The output may include serial numbers.

## Uninstall

Choose **Quit** from the tray menu and remove any custom shortcuts.

### Remove the RPM

```bash
sudo dnf remove moonhalo
```

### Remove a build from source

Remove the files installed in your account.

```bash
rm -f -- "$HOME/.local/bin/moonhalo" \
  "$HOME/.local/share/applications/de.diylab.moonhalo.desktop" \
  "$HOME/.local/share/icons/hicolor/scalable/apps/de.diylab.moonhalo.svg" \
  "$HOME/.local/share/licenses/moonhalo/LICENSE"
```

## License

MoonHalo is free software. You may redistribute it and modify it under the [GNU General Public License](LICENSE) as published by the Free Software Foundation, either version 3 or, at your option, any later version (`GPL-3.0-or-later`).

MoonHalo comes without warranty to the extent permitted by law. The full license is installed in `share/licenses/moonhalo/LICENSE` under the installation prefix. Qt, KDE Frameworks and ddcutil retain their respective licenses.
