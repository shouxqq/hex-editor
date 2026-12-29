# ByteEditor

Konsolenprogramm in C++17. Es zeigt eine Datei Byte für Byte als Tabelle (Offset, HEX, BIN, Zeichen).
Einzelne Bytes lassen sich in HEX, BIN oder als Zeichen überschreiben und speichern.

Portfolio-Projekt im Kurs „Programmierung mit C/C++“ (DLBROEPRS01_D), IU Internationale Hochschule.

## Bauen und testen

Windows mit Visual Studio 2022 (C++-Workload):

```powershell
cd ByteEditor
.\build.bat
```

Das Skript baut Programm und Tests und startet die Tests. Alternativ mit CMake ab 3.15 (im Ordner `ByteEditor`):

```
cmake -S . -B build-cmake
cmake --build build-cmake --config Release
ctest --test-dir build-cmake -C Release
```

Getestet unter Windows 10 mit MSVC 19.44. Linux und macOS sind nicht getestet.

## Starten

```powershell
cd ByteEditor
.\build\byteeditor.exe testdata\hallo.txt
```

Ohne Argument fragt das Programm nach dem Dateipfad.

| Befehl | Wirkung |
|---|---|
| `n` / `p` | nächste / vorherige Seite |
| `g <Adresse>` | zu einer Adresse springen (`16` oder `0x10`) |
| `e <Adresse> h <Wert>` | Byte in HEX ändern (`e 0x10 h 4F`) |
| `e <Adresse> b <Wert>` | Byte in BIN ändern (`e 16 b 01001111`) |
| `e <Adresse> c <Wert>` | Byte als Zeichen ändern (`e 16 c O`) |
| `u` | letzte Änderung zurücknehmen |
| `s` / `q` / `?` | speichern / beenden / Hilfe |

## Aufbau

| Datei | Modul |
|---|---|
| `ByteEditor/src/FileBuffer` | Dateiverwaltung und Speicher |
| `ByteEditor/src/PageView` | Visualisierung und Formatierung |
| `ByteEditor/src/ByteConverter` | Eingabevalidierung und Konvertierung |
| `ByteEditor/src/EditorApp`, `ByteEditor/src/main.cpp` | Steuerung und Interaktion |
| `ByteEditor/tests/tests.cpp` | automatische Tests |

![Klassendiagramm](ByteEditor/docs/uml/2_klassen.svg)

Weitere UML-Diagramme liegen in `ByteEditor/docs/uml`.

## Grenzen

- Nur Überschreiben, kein Einfügen oder Löschen. Die Dateigröße bleibt gleich.
- Dateien bis 64 MiB.
- Keine Suche, kein Redo, keine Sicherungskopie.


