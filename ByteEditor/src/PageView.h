/**
 * @file    PageView.h
 * @brief   Tabellarische Anzeige einer Seite (16 Bytes) der Datei.
 *
 * Jede Tabellenzeile zeigt ein Byte: Offset, HEX, BIN und Zeichen.
 * Geänderte, noch nicht gespeicherte Bytes sind mit '*' markiert.
 *
 * Ablauf: PageView merkt sich nur die Seitennummer. render() holt die Bytes
 * dieser Seite aus FileBuffer, lässt sie von ByteConverter umwandeln und
 * gibt die fertige Tabelle als String zurück. Die Ausgabe auf der Konsole
 * macht EditorApp. So lässt sich die Anzeige ohne Konsole testen.
 *
 * Grenzen:
 *  - Keine Farben, keine Anpassung an die Fensterbreite.
 *  - Nur lesender Zugriff auf FileBuffer, Daten ändern geht hier nicht.
 */

#ifndef PAGEVIEW_H
#define PAGEVIEW_H

#include <cstddef>
#include <string>

class FileBuffer; // Vorwärtsdeklaration reicht, weil hier nur eine Referenz gespeichert wird

/**
 * @brief Seitenweise Darstellung des Dateiinhalts.
 *
 * Wird von EditorApp gesteuert (blättern, springen) und liest aus FileBuffer.
 */
class PageView {
public:
    /// Tabellenzeilen pro Seite, also auch Bytes pro Seite.
    static constexpr std::size_t kRowsPerPage = 16;

    /**
     * @param buffer Datenquelle. Wird nur als Referenz gespeichert, muss
     *               also länger leben als die PageView.
     */
    explicit PageView(const FileBuffer& buffer);

    /**
     * @brief Baut die aktuelle Seite auf.
     * @return Kopfzeile und Tabelle als mehrzeiliger Text.
     */
    std::string render() const;

    /// Eine Seite vor. Gibt false zurück, wenn schon die letzte Seite aktiv ist.
    bool nextPage();

    /// Eine Seite zurück. Gibt false zurück, wenn schon die erste Seite aktiv ist.
    bool previousPage();

    /**
     * @brief Springt zu der Seite, auf der offset liegt.
     * @param offset Position ab 0.
     * @throws std::out_of_range offset liegt hinter dem Dateiende.
     */
    void showOffset(std::size_t offset);

private:
    /// Anzahl der Seiten. Mindestens 1, damit auch eine leere Datei eine Seite hat.
    std::size_t pageCount() const;

    const FileBuffer& buffer_;
    std::size_t page_ = 0; // aktuelle Seite, ab 0 gezählt
};

#endif // PAGEVIEW_H
