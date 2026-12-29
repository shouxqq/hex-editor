/**
 * @file    main.cpp
 * @brief   Einstiegspunkt von ByteEditor.
 *
 * ByteEditor zeigt eine beliebige Datei Byte für Byte als Tabelle an
 * (Offset, HEX, BIN, Zeichen). Einzelne Bytes lassen sich in allen drei
 * Formen überschreiben und speichern.
 *
 * Aufbau (vier Module):
 *  - FileBuffer    : Datei laden, Bytes halten, speichern
 *  - PageView      : Seite als Tabelle aufbereiten
 *  - ByteConverter : Eingaben prüfen, HEX/BIN/Zeichen umwandeln
 *  - EditorApp     : Befehle lesen und ausführen (diese Datei startet sie)
 *
 * Ablauf: Pfad als Terminal-Argument (byteeditor <Datei>) oder per Abfrage.
 * FileBuffer lädt die Datei in den RAM. EditorApp liest Befehle,
 * ByteConverter prüft die Werte, FileBuffer übernimmt sie, PageView zeigt
 * das Ergebnis. Auf die Festplatte geschrieben wird erst mit Befehl s.
 *
 * Grenzen:
 *  - Kein Einfügen oder Löschen von Bytes, die Dateigröße bleibt gleich.
 *  - Maximal 64 MiB, weil die ganze Datei im RAM liegt.
 *  - Keine Suche, kein Redo, keine grafische Oberfläche.
 *  - Umlaute aus der Datei werden nicht angezeigt. Alles außerhalb von
 *    druckbarem ASCII erscheint als Punkt.
 *  - Nicht thread-sicher, keine Dateisperre gegen andere Programme.
 */

#include "EditorApp.h"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

#ifdef _WIN32
#define NOMINMAX // sonst definiert windows.h min/max als Makros und std::min/std::max brechen
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {

/**
 * @brief Stellt die Windows-Konsole für die Laufzeit des Programms auf UTF-8.
 *
 * RAII: Der Konstruktor merkt sich die alten Codepages und setzt die neuen,
 * der Destruktor stellt die alten wieder her, auch bei einem frühen return.
 * Unter Linux und macOS ist die Klasse leer, dort ist nichts zu tun.
 */
class ConsoleSetup {
public:
#ifdef _WIN32
    ConsoleSetup()
        : oldOutput_(GetConsoleOutputCP()), oldInput_(GetConsoleCP())
    {
        SetConsoleOutputCP(CP_UTF8); // Quelltext und Meldungen sind UTF-8 (/utf-8 beim Bauen)
        SetConsoleCP(GetACP());      // Eingabe in ANSI-Codepage, so passen Pfade mit Umlauten

        // Vollpufferung: Ohne Puffer gibt Windows jedes Byte einzeln aus.
        // Umlaute bestehen in UTF-8 aus zwei Bytes und kämen dann kaputt an.
        std::setvbuf(stdout, nullptr, _IOFBF, 8192);
    }

    ~ConsoleSetup()
    {
        std::cout.flush(); // Rest ausgeben, solange die Konsole noch auf UTF-8 steht
        SetConsoleOutputCP(oldOutput_);
        SetConsoleCP(oldInput_);
    }

    // Nicht kopierbar, sonst würde jede Kopie im Destruktor erneut zurückstellen.
    ConsoleSetup(const ConsoleSetup&) = delete;
    ConsoleSetup& operator=(const ConsoleSetup&) = delete;

private:
    UINT oldOutput_;
    UINT oldInput_;
#endif
};

} // namespace

/**
 * @brief Startet den Editor.
 * @param argc Anzahl der Argumente.
 * @param argv argv[1] ist optional der Pfad der Datei.
 * @return EXIT_SUCCESS nach einer Sitzung, EXIT_FAILURE, wenn keine Datei
 *         geöffnet wurde.
 */
int main(int argc, char* argv[])
{
    // [[maybe_unused]], weil das Objekt nur über Konstruktor und Destruktor
    // wirkt und unter Linux leer ist. Sonst kann der Compiler warnen.
    [[maybe_unused]] const ConsoleSetup console;

    const std::string startPath = (argc > 1) ? argv[1] : "";
    EditorApp app(std::cin, std::cout);
    return app.run(startPath) ? EXIT_SUCCESS : EXIT_FAILURE;
}
