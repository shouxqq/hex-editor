/**
 * @file    FileBuffer.cpp
 * @brief   Implementierung von FileBuffer (Laden, Ändern, Undo, Speichern).
 *
 * Datenfluss: Datei -> saved_ und current_ -> Änderungen nur in current_ ->
 * save() schreibt die Unterschiede zurück und setzt saved_ = current_.
 *
 * Grenze: Fällt mitten in save() der Strom aus, kann ein Teil der
 * geänderten Bytes fehlen. Die übrigen Bytes der Datei bleiben aber
 * unberührt, weil sie gar nicht neu geschrieben werden.
 */

#include "FileBuffer.h"

#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace fs = std::filesystem;

void FileBuffer::load(const fs::path& path)
{
    // --- Datei prüfen ---
    // Die Varianten mit error_code werfen keine filesystem_error-Exceptions.
    // So kann ich eigene, verständliche Meldungen auf Deutsch werfen.
    std::error_code error;
    if (!fs::is_regular_file(path, error)) {
        throw std::runtime_error("Datei nicht gefunden oder keine normale Datei.");
    }
    const std::uintmax_t fileSize = fs::file_size(path, error);
    if (error) {
        throw std::runtime_error("Dateigröße kann nicht ermittelt werden.");
    }
    if (fileSize > kMaxFileSize) {
        throw std::runtime_error("Datei ist zu groß (Grenze: 64 MiB).");
    }

    // --- Datei lesen ---
    // std::ios::binary ist Pflicht: Im Textmodus macht Windows aus "\r\n"
    // ein "\n". Dann stimmen Offsets und Werte nicht mehr mit der Datei.
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Datei kann nicht geöffnet werden.");
    }
    std::vector<std::uint8_t> content(static_cast<std::size_t>(fileSize));
    // read() erwartet char*, die Daten liegen aber als uint8_t vor. Beide sind
    // 1 Byte groß, deshalb ist der reinterpret_cast hier unkritisch.
    input.read(reinterpret_cast<char*>(content.data()),
               static_cast<std::streamsize>(content.size()));
    if (static_cast<std::size_t>(input.gcount()) != content.size()) {
        throw std::runtime_error("Datei konnte nicht vollständig gelesen werden.");
    }

    // --- Zustand übernehmen ---
    // Die Attribute werden erst hier geändert. Wirft weiter oben etwas, bleibt
    // die vorher geladene Datei also komplett erhalten.
    path_ = path;
    saved_ = content;
    current_ = std::move(content); // spart die zweite Kopie
    history_.clear();
}

void FileBuffer::save()
{
    // --- Datei prüfen ---
    // Bei anderer Größe passen die Offsets nicht mehr. Dann lieber gar nichts
    // schreiben, als fremde Daten zu überschreiben.
    std::error_code error;
    const std::uintmax_t sizeOnDisk = fs::file_size(path_, error);
    if (error || sizeOnDisk != current_.size()) {
        throw std::runtime_error("Datei fehlt oder ihre Größe wurde von außen geändert. "
                                 "Es wurde nichts gespeichert.");
    }

    // --- Geänderte Bytes schreiben ---
    // in|out öffnet die Datei, ohne sie zu leeren. Nur mit out würde sie auf
    // 0 Bytes gekürzt, und bei einem Abbruch wäre alles weg.
    std::fstream file(path_, std::ios::in | std::ios::out | std::ios::binary);
    if (!file) {
        throw std::runtime_error("Datei ist nicht beschreibbar.");
    }
    for (std::size_t offset = 0; offset < current_.size(); ++offset) {
        if (isChanged(offset)) {
            file.seekp(static_cast<std::streamoff>(offset));
            file.put(static_cast<char>(current_[offset]));
        }
    }

    // --- Erfolg prüfen ---
    // Der Stream puffert. Ein Schreibfehler zeigt sich oft erst beim close().
    file.close();
    if (!file) {
        throw std::runtime_error("Beim Schreiben ist ein Fehler aufgetreten.");
    }
    saved_ = current_;
}

std::uint8_t FileBuffer::byteAt(std::size_t offset) const
{
    requireValidOffset(offset);
    return current_[offset];
}

void FileBuffer::setByte(std::size_t offset, std::uint8_t value)
{
    requireValidOffset(offset);
    if (current_[offset] == value) {
        return; // sonst gäbe es einen Undo-Schritt, der nichts sichtbar ändert
    }
    history_.push_back({offset, current_[offset]});
    current_[offset] = value;
}

std::size_t FileBuffer::undo()
{
    if (history_.empty()) {
        throw std::logic_error("Es gibt keine Änderung zum Zurücknehmen.");
    }
    const Change last = history_.back();
    history_.pop_back();
    current_[last.offset] = last.oldValue;
    return last.offset;
}

bool FileBuffer::isChanged(std::size_t offset) const
{
    requireValidOffset(offset);
    return current_[offset] != saved_[offset];
}

bool FileBuffer::hasUnsavedChanges() const
{
    // Bewusst Vergleich statt bool-Merker: Wird ein Byte wieder auf seinen
    // alten Wert gesetzt, gilt die Datei auch wieder als unverändert.
    return current_ != saved_;
}

std::size_t FileBuffer::size() const
{
    return current_.size();
}

const fs::path& FileBuffer::path() const
{
    return path_;
}

void FileBuffer::requireValidOffset(std::size_t offset) const
{
    if (offset >= current_.size()) {
        throw std::out_of_range("Adresse " + std::to_string(offset)
                                + " liegt außerhalb der Datei (Größe: "
                                + std::to_string(current_.size()) + " Bytes).");
    }
}
