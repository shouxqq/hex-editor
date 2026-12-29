/**
 * @file    EditorApp.cpp
 * @brief   Implementierung von EditorApp (Dateiauswahl, Hauptschleife, Befehle).
 *
 * Pro Zeile: erstes Wort = Befehl, Rest = Argumente. Der Befehl ruft das
 * passende Modul auf, danach kommt Ergebnis oder Fehlermeldung.
 *
 * Grenze: EditorApp prüft Werte und Adressen nicht selbst. Die Schreibweise
 * prüft ByteConverter, den Bereich prüft FileBuffer.
 */

#include "EditorApp.h"

#include "ByteConverter.h"

#include <exception>

namespace {

/// Entfernt Leerzeichen und Tabs am Anfang und Ende.
std::string trim(const std::string& text)
{
    const std::size_t begin = text.find_first_not_of(" \t");
    if (begin == std::string::npos) {
        return "";
    }
    return text.substr(begin, text.find_last_not_of(" \t") - begin + 1);
}

/**
 * @brief Schneidet das erste Wort vom Text ab.
 * @param text Eingabe. Enthält danach nur noch den Rest (Referenz!).
 * @return Das erste Wort oder "", wenn text leer ist.
 */
std::string takeWord(std::string& text)
{
    const std::size_t begin = text.find_first_not_of(" \t");
    if (begin == std::string::npos) {
        text.clear();
        return "";
    }
    const std::size_t end = text.find_first_of(" \t", begin);
    const std::string word = text.substr(begin, end - begin);

    // Absichtlich nur EIN Trennzeichen überspringen. Bei "e 5 c  " bleibt so
    // das zweite Leerzeichen übrig und kann als Zeichen-Wert dienen.
    text = (end == std::string::npos) ? "" : text.substr(end + 1);
    return word;
}

/**
 * @brief Bereinigt einen eingegebenen Pfad.
 *
 * Zieht man unter Windows eine Datei ins Konsolenfenster, steht der Pfad in
 * Anführungszeichen, sobald er Leerzeichen enthält. Die werden hier entfernt.
 */
std::string cleanPath(const std::string& text)
{
    const std::string path = trim(text);
    if (path.size() >= 2 && path.front() == '"' && path.back() == '"') {
        return path.substr(1, path.size() - 2);
    }
    return path;
}

} // namespace

EditorApp::EditorApp(std::istream& in, std::ostream& out)
    : in_(in), out_(out), view_(buffer_)
{
}

bool EditorApp::run(const std::string& startPath)
{
    out_ << "=== ByteEditor: Dateien in HEX, BIN und Zeichen bearbeiten ===\n\n";
    if (!openFile(cleanPath(startPath))) {
        return false;
    }

    showHelp();
    showPage();

    std::string line;
    while (readLine("\nBefehl (? = Hilfe): ", line)) {
        if (!execute(line)) {
            return true;
        }
    }

    // Eingabe zu Ende (EOF), also keine Rückfrage mehr möglich. Ungefragt
    // speichern wäre riskanter als verwerfen, deshalb wird verworfen.
    if (buffer_.hasUnsavedChanges()) {
        out_ << "\nEingabe beendet. Ungespeicherte Änderungen wurden verworfen.\n";
    }
    return true;
}

bool EditorApp::openFile(std::string path)
{
    while (true) {
        if (path.empty()) {
            std::string input;
            if (!readLine("Dateipfad (leer = beenden): ", input)) {
                return false;
            }
            path = cleanPath(input);
            if (path.empty()) {
                return false;
            }
        }

        try {
            buffer_.load(path);
            return true;
        } catch (const std::exception& error) {
            out_ << "Fehler: " << error.what() << '\n';
            path.clear(); // nächster Durchlauf fragt neu nach
        }
    }
}

bool EditorApp::execute(const std::string& line)
{
    std::string arguments = line;
    const std::string command = takeWord(arguments);

    // Alle Module melden Fehler per Exception. Der gemeinsame catch-Block
    // unten fängt sie ab, damit keine Fehleingabe das Programm beendet.
    try {
        if (command == "n") {
            if (!view_.nextPage()) {
                out_ << "Das ist die letzte Seite.\n";
            }
            showPage();
        } else if (command == "p") {
            if (!view_.previousPage()) {
                out_ << "Das ist die erste Seite.\n";
            }
            showPage();
        } else if (command == "g") {
            view_.showOffset(ByteConverter::parseAddress(trim(arguments)));
            showPage();
        } else if (command == "e") {
            editByte(arguments);
            showPage();
        } else if (command == "u") {
            view_.showOffset(buffer_.undo()); // zur zurückgesetzten Stelle springen
            showPage();
        } else if (command == "s") {
            buffer_.save();
            out_ << "Gespeichert.\n";
        } else if (command == "q") {
            return !confirmQuit(); // Achtung: true heißt hier "weiterarbeiten"
        } else if (command == "?") {
            showHelp();
        } else {
            out_ << "Unbekannter Befehl. Mit ? erscheint die Hilfe.\n";
        }
    } catch (const std::exception& error) {
        out_ << "Fehler: " << error.what() << '\n';
    }
    return true;
}

void EditorApp::editByte(std::string arguments)
{
    // --- Eingabe zerlegen und umwandeln ---
    // Wirft eine der Funktionen, ist noch nichts geändert.
    const std::size_t offset = ByteConverter::parseAddress(takeWord(arguments));
    const ByteFormat format = ByteConverter::parseFormat(takeWord(arguments));

    // Bei Zeichen nicht trimmen, sonst könnte man kein Leerzeichen eingeben.
    const std::string text = (format == ByteFormat::Character) ? arguments : trim(arguments);
    const std::uint8_t value = ByteConverter::parseByte(text, format);

    // --- Byte überschreiben ---
    buffer_.setByte(offset, value);
    view_.showOffset(offset); // Seite mit der Änderung anzeigen
}

bool EditorApp::confirmQuit()
{
    if (!buffer_.hasUnsavedChanges()) {
        return true;
    }

    std::string input;
    if (!readLine("Änderungen speichern? (j = ja, n = nein, sonst = zurück): ", input)) {
        return true; // EOF: beenden ohne speichern, wie in run()
    }
    const std::string answer = trim(input);
    if (answer == "j") {
        buffer_.save();
        out_ << "Gespeichert.\n";
        return true;
    }
    return answer == "n";
}

void EditorApp::showPage()
{
    out_ << '\n' << view_.render();
}

void EditorApp::showHelp()
{
    out_ << "\nBefehle:\n"
         << "  n                      nächste Seite\n"
         << "  p                      vorherige Seite\n"
         << "  g <Adresse>            zu einer Adresse springen\n"
         << "  e <Adresse> h <Wert>   Byte in HEX ändern       (e 0x10 h 4F)\n"
         << "  e <Adresse> b <Wert>   Byte in BIN ändern       (e 16 b 01001111)\n"
         << "  e <Adresse> c <Wert>   Byte als Zeichen ändern  (e 16 c O)\n"
         << "  u                      letzte Änderung zurücknehmen\n"
         << "  s                      speichern\n"
         << "  q                      beenden\n"
         << "  ?                      diese Hilfe\n"
         << "Adressen: dezimal (16) oder hexadezimal (0x10)\n";
}

bool EditorApp::readLine(const std::string& prompt, std::string& line)
{
    // flush, damit der Prompt sichtbar ist, bevor getline() blockiert.
    out_ << prompt << std::flush;
    if (!std::getline(in_, line)) {
        return false;
    }
    // Kommt die Eingabe aus einer Windows-Textdatei (z. B. per Umleitung
    // unter Linux), hängt am Zeilenende noch ein '\r'. Das wird entfernt.
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}
