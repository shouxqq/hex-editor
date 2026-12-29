/**
 * @file    FileBuffer.h
 * @brief   Datei laden, einzelne Bytes ändern und wieder speichern.
 *
 * FileBuffer ist das einzige Modul, das die Datei auf der Festplatte
 * anfasst. Alle anderen Module lesen und ändern Bytes nur über diese Klasse.
 *
 * Ablauf: load() liest die Datei komplett in den RAM. Dabei entstehen zwei
 * Kopien: current_ bekommt alle Änderungen, saved_ bleibt der Stand auf der
 * Festplatte. Was sich zwischen beiden unterscheidet, ist "geändert".
 * save() schreibt genau diese Bytes an ihre Stelle in der Datei zurück.
 *
 * Grenzen:
 *  - Nur Überschreiben. Einfügen und Löschen gibt es nicht, die Dateigröße
 *    bleibt immer gleich.
 *  - Maximal 64 MiB, weil die ganze Datei im RAM liegt.
 *  - Keine Sicherungskopie, kein "Speichern unter".
 *  - Nicht thread-sicher. Ändert ein anderes Programm die Datei, merkt
 *    save() das nur, wenn sich dabei die Größe ändert.
 */

#ifndef FILEBUFFER_H
#define FILEBUFFER_H

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

/**
 * @brief Hält den Dateiinhalt und die Liste der Änderungen.
 *
 * Gehört der EditorApp. PageView bekommt eine konstante Referenz darauf und
 * liest nur die Bytes der aktuellen Seite.
 */
class FileBuffer {
public:
    /// Größte Datei, die geladen wird (64 MiB).
    static constexpr std::uintmax_t kMaxFileSize = 64u * 1024u * 1024u;

    /**
     * @brief Lädt eine Datei komplett in den Speicher.
     *
     * Schlägt das Laden fehl, bleibt die vorher geladene Datei erhalten.
     *
     * @param path Pfad der Datei.
     * @throws std::runtime_error Datei fehlt, ist zu groß oder nicht lesbar.
     */
    void load(const std::filesystem::path& path);

    /**
     * @brief Schreibt alle geänderten Bytes in die Datei zurück.
     * @throws std::runtime_error Datei ist nicht beschreibbar oder ihre
     *         Größe hat sich seit dem Laden geändert.
     */
    void save();

    /**
     * @brief Liefert den aktuellen Wert eines Bytes.
     * @param offset Position ab 0.
     * @return Der Wert inklusive ungespeicherter Änderungen.
     * @throws std::out_of_range offset liegt hinter dem Dateiende.
     */
    std::uint8_t byteAt(std::size_t offset) const;

    /**
     * @brief Überschreibt ein vorhandenes Byte (nur im Speicher).
     * @param offset Position ab 0.
     * @param value  Neuer Wert.
     * @throws std::out_of_range offset liegt hinter dem Dateiende.
     */
    void setByte(std::size_t offset, std::uint8_t value);

    /**
     * @brief Nimmt die letzte Änderung zurück.
     * @return Offset des zurückgesetzten Bytes, damit die Anzeige dorthin
     *         springen kann.
     * @throws std::logic_error Es gibt keine Änderung mehr.
     */
    std::size_t undo();

    /**
     * @brief Prüft, ob ein Byte vom Stand auf der Festplatte abweicht.
     * @param offset Position ab 0.
     * @return true bei einer ungespeicherten Änderung.
     * @throws std::out_of_range offset liegt hinter dem Dateiende.
     */
    bool isChanged(std::size_t offset) const;

    /// true, wenn mindestens ein Byte ungespeichert geändert ist.
    bool hasUnsavedChanges() const;

    /// Dateigröße in Bytes.
    std::size_t size() const;

    /// Pfad der zuletzt geladenen Datei.
    const std::filesystem::path& path() const;

private:
    /// Ein Eintrag für undo(): wo geändert wurde und was vorher dort stand.
    struct Change {
        std::size_t offset;
        std::uint8_t oldValue;
    };

    /**
     * @brief Gemeinsame Bereichsprüfung für alle Zugriffe per Offset.
     * @throws std::out_of_range offset liegt hinter dem Dateiende.
     */
    void requireValidOffset(std::size_t offset) const;

    std::filesystem::path path_;
    std::vector<std::uint8_t> current_; // Stand mit allen Änderungen
    std::vector<std::uint8_t> saved_;   // Stand auf der Festplatte
    std::vector<Change> history_;       // als Stapel genutzt, neueste Änderung hinten
};

#endif // FILEBUFFER_H
