/**
 * @file    tests.cpp
 * @brief   Automatische Tests für alle vier Module.
 *
 * Erst wird jedes Modul einzeln getestet, danach das Zusammenspiel in
 * kompletten Sitzungen. Bewusst ohne Test-Framework (z. B. GoogleTest),
 * damit das Projekt ohne zusätzliche Bibliotheken baut.
 *
 * Ablauf: Die Makros CHECK und CHECK_THROWS zählen Erfolge und Fehler.
 * Testdateien landen in einem eigenen Ordner im Temp-Verzeichnis.
 * EditorApp bekommt statt der Konsole stringstreams mit fertigen Befehlen.
 *
 * Grenze: Die echte Windows-Konsole (Schrift, Codepage, Umlaute) wird hier
 * nicht geprüft. Das wurde von Hand getestet.
 */

#include "ByteConverter.h"
#include "EditorApp.h"
#include "FileBuffer.h"
#include "PageView.h"

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace {

int passedChecks = 0;
int failedChecks = 0;

/**
 * @brief Zählt ein Prüfergebnis und meldet Fehler mit Zeilennummer.
 * @param ok   Ergebnis der Prüfung.
 * @param text Geprüfter Ausdruck als Text.
 * @param line Zeile im Quelltext.
 */
void report(bool ok, const char* text, int line)
{
    if (ok) {
        ++passedChecks;
    } else {
        ++failedChecks;
        std::cout << "  FEHLER in Zeile " << line << ": " << text << '\n';
    }
}

// Makros statt Funktionen: Nur ein Makro kommt per #condition an den Ausdruck
// als Text und per __LINE__ an die Zeile der Aufrufstelle.
// do { ... } while (false) sorgt dafür, dass CHECK_THROWS wie eine einzelne
// Anweisung funktioniert, auch in einem if ohne geschweifte Klammern.
#define CHECK(condition) report((condition), #condition, __LINE__)
#define CHECK_THROWS(expression, ExceptionType)            \
    do {                                                   \
        bool caught = false;                               \
        try {                                              \
            (void)(expression);                            \
        } catch (const ExceptionType&) {                   \
            caught = true;                                 \
        }                                                  \
        report(caught, #expression " wirft " #ExceptionType, __LINE__); \
    } while (false)

/**
 * @brief Temporärer Ordner für Testdateien (RAII).
 *
 * Der Konstruktor legt den Ordner frisch an, der Destruktor löscht ihn
 * wieder. So bleiben auch nach einem Testabbruch keine Dateien liegen.
 */
class TempFolder {
public:
    TempFolder()
        : path_(fs::temp_directory_path() / "byteeditor_tests")
    {
        fs::remove_all(path_);
        fs::create_directories(path_);
    }

    ~TempFolder()
    {
        std::error_code ignored; // Variante ohne throw, ein Destruktor darf nicht werfen
        fs::remove_all(path_, ignored);
    }

    TempFolder(const TempFolder&) = delete;
    TempFolder& operator=(const TempFolder&) = delete;

    /**
     * @brief Legt eine Testdatei im Ordner an.
     * @param name    Dateiname.
     * @param content Inhalt, Byte für Byte (darf '\0' enthalten).
     * @return Der vollständige Pfad der Datei.
     */
    fs::path write(const std::string& name, const std::string& content) const
    {
        const fs::path file = path_ / name;
        std::ofstream(file, std::ios::binary) << content;
        return file;
    }

    /// Pfad des Ordners.
    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

/// Liest eine Datei komplett und gibt den Inhalt Byte für Byte zurück.
std::string readAll(const fs::path& path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

/// true, wenn part irgendwo in text vorkommt.
bool contains(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

/**
 * @brief Spielt eine komplette Editor-Sitzung ohne Konsole ab.
 * @param startPath Wie das Terminal-Argument, darf leer sein.
 * @param input     Eingaben des "Benutzers", eine pro Zeile.
 * @return Die gesamte Ausgabe des Editors, zum Durchsuchen mit contains().
 */
std::string runSession(const std::string& startPath, const std::string& input)
{
    std::istringstream in(input);
    std::ostringstream out;
    EditorApp(in, out).run(startPath);
    return out.str();
}

/// Anzeige und Eingabe aller Formen, inklusive Fehleingaben.
void testByteConverter()
{
    using namespace ByteConverter;

    // --- Anzeige ---
    CHECK(toHex(0x00) == "00");
    CHECK(toHex(0x4F) == "4F");
    CHECK(toHex(0xFF) == "FF");
    CHECK(toBinary(0x00) == "00000000");
    CHECK(toBinary(0x4F) == "01001111");
    CHECK(toBinary(0x80) == "10000000");
    CHECK(toPrintable('A') == 'A');
    CHECK(toPrintable(0x1F) == '.');
    CHECK(toPrintable(0x20) == ' ');
    CHECK(toPrintable(0x7E) == '~');
    CHECK(toPrintable(0x7F) == '.');
    CHECK(toPrintable(0xE4) == '.');

    // --- Hin- und Rückweg für alle 256 Werte ---
    bool allEqual = true;
    for (int i = 0; i < 256; ++i) {
        const auto value = static_cast<std::uint8_t>(i);
        allEqual = allEqual && parseByte(toHex(value), ByteFormat::Hex) == value
                   && parseByte(toBinary(value), ByteFormat::Binary) == value;
    }
    CHECK(allEqual);

    // --- Eingabe von Werten ---
    CHECK(parseByte("4f", ByteFormat::Hex) == 0x4F);
    CHECK(parseByte("0x4F", ByteFormat::Hex) == 0x4F);
    CHECK(parseByte("F", ByteFormat::Hex) == 0x0F);
    CHECK(parseByte("101", ByteFormat::Binary) == 5);
    CHECK(parseByte(" ", ByteFormat::Character) == 0x20);
    CHECK_THROWS(parseByte("", ByteFormat::Hex), std::invalid_argument);
    CHECK_THROWS(parseByte("0x", ByteFormat::Hex), std::invalid_argument);
    CHECK_THROWS(parseByte("G1", ByteFormat::Hex), std::invalid_argument);
    CHECK_THROWS(parseByte("100", ByteFormat::Hex), std::invalid_argument);
    CHECK_THROWS(parseByte("-1", ByteFormat::Hex), std::invalid_argument);
    CHECK_THROWS(parseByte("1012", ByteFormat::Binary), std::invalid_argument);
    CHECK_THROWS(parseByte("100000000", ByteFormat::Binary), std::invalid_argument);
    CHECK_THROWS(parseByte("", ByteFormat::Character), std::invalid_argument);
    CHECK_THROWS(parseByte("AB", ByteFormat::Character), std::invalid_argument);
    CHECK_THROWS(parseByte("\xE4", ByteFormat::Character), std::invalid_argument);

    // --- Form und Adresse ---
    CHECK(parseFormat("b") == ByteFormat::Binary);
    CHECK_THROWS(parseFormat("x"), std::invalid_argument);
    CHECK(parseAddress("31") == 31);
    CHECK(parseAddress("0x1F") == 31);
    CHECK_THROWS(parseAddress(""), std::invalid_argument);
    CHECK_THROWS(parseAddress("-1"), std::invalid_argument);
    CHECK_THROWS(parseAddress("12abc"), std::invalid_argument);
    CHECK_THROWS(parseAddress("99999999999999999999999"), std::invalid_argument);
}

/// Laden, Ändern, Undo, Speichern und die Fehlerfälle beim Dateizugriff.
void testFileBuffer(const TempFolder& folder)
{
    // --- Laden, ändern, zurücknehmen ---
    const fs::path file = folder.write("buffer.bin", std::string("A\r\n\0Z", 5));
    FileBuffer buffer;
    buffer.load(file);
    CHECK(buffer.size() == 5);
    CHECK(buffer.byteAt(1) == 0x0D);
    CHECK(buffer.byteAt(3) == 0x00);
    CHECK_THROWS(buffer.byteAt(5), std::out_of_range);
    CHECK_THROWS(buffer.setByte(5, 0), std::out_of_range);
    CHECK_THROWS(buffer.undo(), std::logic_error);

    buffer.setByte(0, 'B');
    CHECK(buffer.isChanged(0));
    CHECK(!buffer.isChanged(1));
    CHECK(readAll(file)[0] == 'A'); // Vor save() bleibt die Datei unberührt
    CHECK(buffer.undo() == 0);
    CHECK(!buffer.hasUnsavedChanges());
    buffer.setByte(0, 'A');
    CHECK_THROWS(buffer.undo(), std::logic_error); // Gleicher Wert zählt nicht

    // --- Speichern ---
    buffer.setByte(0, 'B');
    buffer.setByte(4, 0xFF);
    buffer.save();
    CHECK(!buffer.hasUnsavedChanges());
    CHECK(readAll(file) == std::string("B\r\n\0\xFF", 5));
    buffer.undo();
    CHECK(buffer.hasUnsavedChanges()); // Zurücknehmen geht auch nach save()

    // --- Fehlerfälle ---
    CHECK_THROWS(buffer.load(folder.path() / "fehlt.bin"), std::runtime_error);
    CHECK_THROWS(buffer.load(folder.path()), std::runtime_error);
    CHECK(buffer.size() == 5); // Fehlgeschlagenes Laden ändert nichts

    folder.write("buffer.bin", "kurz");
    CHECK_THROWS(buffer.save(), std::runtime_error);
    CHECK(readAll(file) == "kurz");

    const fs::path locked = folder.write("locked.bin", "abc");
    buffer.load(locked);
    buffer.setByte(0, 'X');
    fs::permissions(locked, fs::perms::owner_read);
    CHECK_THROWS(buffer.save(), std::runtime_error);
    CHECK(buffer.hasUnsavedChanges());
    fs::permissions(locked, fs::perms::owner_all);
    CHECK(readAll(locked) == "abc");

    const fs::path big = folder.write("big.bin", "");
    fs::resize_file(big, FileBuffer::kMaxFileSize + 1);
    CHECK_THROWS(buffer.load(big), std::runtime_error);
}

/// Seitengrenzen, Springen, Markierung geänderter Bytes, leere Datei.
void testPageView(const TempFolder& folder)
{
    FileBuffer buffer;
    PageView view(buffer);

    // --- Seitengrenzen ---
    buffer.load(folder.write("16.bin", std::string(16, 'a')));
    CHECK(contains(view.render(), "Seite 1 von 1"));
    CHECK(!view.nextPage());

    buffer.load(folder.write("17.bin", std::string(16, 'a') + "\n"));
    CHECK(contains(view.render(), "Seite 1 von 2"));
    CHECK(!view.previousPage());
    CHECK(view.nextPage());
    CHECK(contains(view.render(), "  0x00000010 | 0A  | 00001010 | .\n"));
    CHECK(!contains(view.render(), "0x0000000F"));
    CHECK(view.previousPage());

    // --- Springen und Markieren ---
    view.showOffset(16);
    CHECK(contains(view.render(), "Seite 2 von 2"));
    CHECK_THROWS(view.showOffset(17), std::out_of_range);
    buffer.setByte(16, 'O');
    CHECK(contains(view.render(), "* 0x00000010 | 4F  | 01001111 | O\n"));

    // --- Leere Datei ---
    FileBuffer emptyBuffer;
    PageView emptyView(emptyBuffer);
    emptyBuffer.load(folder.write("leer.bin", ""));
    CHECK(contains(emptyView.render(), "Die Datei ist leer"));
}

/// Komplette Sitzungen über EditorApp, so wie ein Benutzer sie eintippt.
void testEditorSessions(const TempFolder& folder)
{
    // --- Alle drei Eingabeformen und Speichern ---
    const fs::path file = folder.write("sitzung.txt", "Hallo Welt!");
    const std::string name = file.string();
    runSession(name, "e 0 h 4A\ne 0x1 b 01110101\ne 2 c x\ne 4 c  \ns\nq\n");
    CHECK(readAll(file) == "Juxl  Welt!");

    // --- Beenden mit Rückfrage ---
    runSession(name, "e 0 c X\nq\nn\n");
    CHECK(readAll(file) == "Juxl  Welt!");
    runSession(name, "e 0 c X\nq\nz\nu\nq\n"); // z = zurück, u macht rückgängig
    CHECK(readAll(file) == "Juxl  Welt!");
    runSession(name, "e 0 c X\nq\nj\n");
    CHECK(readAll(file) == "Xuxl  Welt!");

    // --- Fehleingaben beenden das Programm nicht ---
    const std::string output = runSession(
        name, "\nfoo\ne\ne 0\ne 0 h\ne 0 h XY\ne 99 h 41\ng 99\ng abc\nu\nn\np\nq\n");
    CHECK(contains(output, "Unbekannter Befehl"));
    CHECK(contains(output, "HEX-Wert braucht"));
    CHECK(contains(output, "Adresse 99 liegt außerhalb der Datei (Größe: 11 Bytes)"));
    CHECK(contains(output, "keine Änderung zum Zurücknehmen"));
    CHECK(contains(output, "letzte Seite"));
    CHECK(contains(output, "erste Seite"));
    CHECK(readAll(file) == "Xuxl  Welt!");

    // --- Dateipfad per Abfrage ---
    const std::string asked = runSession("", "gibtsnicht.bin\n \"" + name + "\" \nq\n");
    CHECK(contains(asked, "Datei nicht gefunden"));
    CHECK(contains(asked, "Datei: sitzung.txt (11 Bytes)"));

    // --- Ende der Eingabe ---
    std::istringstream noInput("");
    std::ostringstream ignored;
    CHECK(!EditorApp(noInput, ignored).run(""));
    CHECK(contains(runSession(name, "e 0 c Y\n"), "verworfen"));
    CHECK(readAll(file) == "Xuxl  Welt!");
}

} // namespace

/**
 * @brief Führt alle Tests aus.
 * @return EXIT_SUCCESS, wenn alle Prüfungen bestanden sind. So kann ctest
 *         das Ergebnis direkt auswerten.
 */
int main()
{
    try {
        const TempFolder folder;
        testByteConverter();
        testFileBuffer(folder);
        testPageView(folder);
        testEditorSessions(folder);
    } catch (const std::exception& error) {
        std::cout << "Unerwarteter Abbruch: " << error.what() << '\n';
        return EXIT_FAILURE;
    }

    std::cout << passedChecks << " Pruefungen bestanden, " << failedChecks << " fehlgeschlagen.\n";
    return failedChecks == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
