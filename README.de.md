# MoonHalo für KDE Plasma 6

[English](README.md) · **Deutsch** · [GPL-3.0-or-later](#lizenz)

Mit MoonHalo steuerst Du die **Ringleuchte auf der Rückseite des BenQ RD280U** direkt im KDE-Systemabschnitt. Du kannst sie ein- und ausschalten, Helligkeit und Farbtemperatur einstellen und zwischen 270° und 360° wechseln.

<img src="docs/moonhalo-de.png" width="378" alt="MoonHalo mit Helligkeit 8, Farbtemperatur 3 und eingeschaltetem 360-Grad-Ring">

MoonHalo ist ein unabhängiges Desktopprogramm in C++20 mit Qt 6 Widgets und KDE Frameworks 6. Es steuert die Leuchte über `ddcutil` und DDC/CI. Bildhelligkeit, Bildschirmfarben, Eingänge und KVM bleiben unverändert.

## Installation unter Fedora

Getestet mit Fedora 45, Plasma 6 unter Wayland und ddcutil 3.0.2. MoonHalo erkennt ausschließlich die EDID-Modellbezeichnung **BenQ RD280U** des Herstellers **BNQ**. RD280UA und RD280UG sind ausgeschlossen.

### Installation per RPM

**[MoonHalo v1.2.0 für Fedora 45 (x86_64) herunterladen](https://github.com/DIYLAB-DE/MoonHalo/releases/download/v1.2.0/moonhalo-1.2.0-1.fc45.x86_64.rpm)**

Das RPM ist unsigniert. Die SHA-256-Prüfsumme zum Abgleichen findest Du in den [Release-Hinweisen](https://github.com/DIYLAB-DE/MoonHalo/releases/tag/v1.2.0).

Öffne im Downloadordner ein Terminal und führe diesen Befehl aus.

```bash
sudo dnf install ./moonhalo-1.2.0-1.fc45.x86_64.rpm
```

DNF installiert fehlende Abhängigkeiten wie `ddcutil` automatisch mit. Starte **MoonHalo** über das Plasma-Anwendungsmenü und klicke dann auf das Ringsymbol im Systemabschnitt.

### Alternativ selbst kompilieren

Installiere zunächst die benötigten Pakete.

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qttools-devel \
  qt6-qtsvg qt6-qttranslations kf6-kstatusnotifieritem-devel kf6-kdbusaddons-devel ddcutil
```

Lade den Quellcode über **Code → Download ZIP** herunter und entpacke ihn. Öffne im entpackten Ordner ein Terminal, um MoonHalo zu bauen und in Deinem Benutzerkonto zu installieren. Bei einem Update schließt Du vorher die laufende Instanz über **Beenden** im Rechtsklickmenü.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix "$HOME/.local"
"$HOME/.local/bin/moonhalo" --show
```

Für das Anwendungsmenü und Kurzbefehle muss `~/.local/bin` im Suchpfad `PATH` Deiner Sitzung stehen.

## Im Alltag

Klicke auf das Ringsymbol im Systemabschnitt, um das Fenster zu öffnen. Im Rechtsklickmenü findest Du **Einschalten**, **Ausschalten** und **Beenden**. Escape schließt das Fenster. MoonHalo läuft im Systemabschnitt weiter.

- Die Helligkeit reicht von **1 bis 10**, die Farbtemperatur von **1 bis 7**. Höhere Temperaturstufen ergeben kälteres Licht. Bei eingeschalteter Leuchte kannst Du zwischen **270°** und **360°** wechseln.
- MoonHalo übernimmt automatisch das helle oder dunkle KDE-Farbschema. Ist Deutsch die erste Systemsprache, erscheint die Oberfläche auf Deutsch. Sonst erscheint sie auf Englisch.
- MoonHalo erkennt den Monitor automatisch und liest beim Öffnen die aktuellen Werte ein. So siehst Du auch Änderungen von einem anderen Rechner. Beim Starten, Aufwachen und Wiederverbinden bleibt die Leuchte unverändert.

Für Tastenkürzel kannst Du in Plasma die Befehle `moonhalo --show`, `moonhalo --on` und `moonhalo --off` verwenden.

## Wenn ein Regler gesperrt ist

Schließe einen einzelnen RD280U an und aktiviere DDC/CI im Bildschirmmenü. Bei mehreren passenden Monitoren sendet MoonHalo keine Befehle. Ein Häkchen zeigt einen bestätigten Zustand. **Zuletzt gesendet** bedeutet, dass der Schaltauftrag erfolgreich war, aber die Bestätigung fehlt. **Ein** und **Aus** funktionieren bei erkanntem Monitor auch dann, wenn das Auslesen fehlschlägt.

MoonHalo prüft das Ziel vor dem Schreiben und liest vor jeder Regleränderung beide Stufen neu. Bei fehlenden oder unplausiblen Werten bleiben die betroffenen Regler gesperrt. Prüfe die Verbindung und öffne das Fenster erneut. Bei Bedarf kannst Du als normaler Benutzer `LC_ALL=C ddcutil detect --terse` aufrufen. Die Ausgabe kann Seriennummern enthalten.

## Deinstallation

Wähle im Systemabschnitt **Beenden** und entferne selbst angelegte Tastenkürzel.

### RPM entfernen

```bash
sudo dnf remove moonhalo
```

### Selbst kompilierte Version entfernen

Lösche die in Deinem Benutzerkonto installierten Dateien.

```bash
rm -f -- "$HOME/.local/bin/moonhalo" \
  "$HOME/.local/share/applications/de.diylab.moonhalo.desktop" \
  "$HOME/.local/share/icons/hicolor/scalable/apps/de.diylab.moonhalo.svg" \
  "$HOME/.local/share/licenses/moonhalo/LICENSE"
```

## Lizenz

MoonHalo ist freie Software. Du darfst das Programm unter den Bedingungen der [GNU General Public License](LICENSE) ändern und weitergeben. Dabei kannst Du Version 3 oder eine beliebige spätere, von der Free Software Foundation veröffentlichte Version wählen (`GPL-3.0-or-later`).

Soweit gesetzlich zulässig, ist die Gewährleistung ausgeschlossen. Den vollständigen englischen Lizenztext findest Du unter `share/licenses/moonhalo/LICENSE` im Installationsverzeichnis. Für Qt, KDE Frameworks und ddcutil gelten die jeweiligen eigenen Lizenzen.
