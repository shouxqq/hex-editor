/**
 * @file    PageView.cpp
 * @brief   Implementierung von PageView (Seiten berechnen, Tabelle bauen).
 *
 * Seite * 16 ergibt den ersten Offset der Seite. Ab dort entstehen bis zu
 * 16 Zeilen mit festen Spaltenbreiten in einem std::ostringstream.
 *
 * Grenze: Die Offset-Spalte hat 8 HEX-Stellen. Das reicht für 4 GiB und
 * damit weit über die Dateigrenze von 64 MiB hinaus.
 */

#include "PageView.h"

#include "ByteConverter.h"
#include "FileBuffer.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

PageView::PageView(const FileBuffer& buffer)
    : buffer_(buffer)
{
}

std::string PageView::render() const
{
    std::ostringstream out;

    // --- Kopfzeile ---
    // u8string() liefert den Dateinamen als UTF-8. Die Konsole ist in main.cpp
    // auf UTF-8 gestellt, so erscheinen auch Umlaute im Namen richtig.
    out << "Datei: " << buffer_.path().filename().u8string() << " (" << buffer_.size()
        << " Bytes)   Seite " << page_ + 1 << " von " << pageCount();
    if (buffer_.hasUnsavedChanges()) {
        out << "   [* = nicht gespeichert]";
    }
    out << "\n\n"
        << "  Offset     | HEX | BIN      | Zeichen\n"
        << "  -----------+-----+----------+--------\n";

    // --- Tabellenzeilen ---
    if (buffer_.size() == 0) {
        out << "  (Die Datei ist leer.)\n";
        return out.str();
    }

    const std::size_t first = page_ * kRowsPerPage;
    // Die letzte Seite kann kürzer sein, deshalb min() mit der Dateigröße.
    const std::size_t end = std::min(first + kRowsPerPage, buffer_.size());
    for (std::size_t offset = first; offset < end; ++offset) {
        const std::uint8_t value = buffer_.byteAt(offset);
        // std::hex und setfill gelten bis auf Weiteres für den Stream. Das ist
        // hier egal, weil out nach render() nicht mehr benutzt wird.
        out << (buffer_.isChanged(offset) ? "* " : "  ")
            << "0x" << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << offset
            << " | " << ByteConverter::toHex(value)
            << "  | " << ByteConverter::toBinary(value)
            << " | " << ByteConverter::toPrintable(value) << '\n';
    }
    return out.str();
}

bool PageView::nextPage()
{
    if (page_ + 1 >= pageCount()) {
        return false;
    }
    ++page_;
    return true;
}

bool PageView::previousPage()
{
    if (page_ == 0) {
        return false;
    }
    --page_;
    return true;
}

void PageView::showOffset(std::size_t offset)
{
    // Der Rückgabewert ist egal. byteAt() wird nur für die Bereichsprüfung
    // aufgerufen. So steht die Regel nur an einer Stelle, in FileBuffer.
    buffer_.byteAt(offset);
    page_ = offset / kRowsPerPage;
}

std::size_t PageView::pageCount() const
{
    // Ganzzahlige Division mit Aufrunden: 16 Bytes -> 1 Seite, 17 Bytes -> 2.
    const std::size_t pages = (buffer_.size() + kRowsPerPage - 1) / kRowsPerPage;
    return std::max<std::size_t>(pages, 1);
}
