/**
 * @file    ByteConverter.cpp
 * @brief   Implementierung der Konvertierungsfunktionen.
 *
 * Die Anzeige (toHex, toBinary) arbeitet mit Bitoperationen. Alle
 * Zahleneingaben laufen über die Hilfsfunktion parseNumber(), die intern
 * std::from_chars nutzt.
 *
 * Grenze: Tippfehler werden nicht korrigiert oder erraten. Eine Eingabe ist
 * entweder gültig oder sie wird abgelehnt.
 */

#include "ByteConverter.h"

#include <charconv>
#include <stdexcept>
#include <system_error>

namespace {

constexpr int kBitsPerByte = 8;
constexpr std::uint8_t kFirstPrintable = 0x20; // Leerzeichen, davor liegen Steuerzeichen
constexpr std::uint8_t kLastPrintable = 0x7E;  // Tilde, 0x7F ist DEL (Steuerzeichen)

/// true, wenn text mit "0x" oder "0X" beginnt.
bool hasHexPrefix(std::string_view text)
{
    return text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
}

/**
 * @brief Wandelt einen Text komplett in eine Zahl um.
 *
 * Template, damit dieselbe Prüfung für uint8_t (Byte) und size_t (Adresse)
 * funktioniert. Den Überlauf erkennt from_chars dann passend zum Zieltyp.
 *
 * @param text  Nur Ziffern, ohne "0x".
 * @param base  Zahlenbasis (2, 10 oder 16).
 * @param value Bekommt bei Erfolg das Ergebnis.
 * @return false bei leerem oder ungültigem Text und bei Überlauf.
 */
template <typename Number>
bool parseNumber(std::string_view text, int base, Number& value)
{
    const char* const end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(text.data(), end, value, base);

    // from_chars hört beim ersten falschen Zeichen auf und meldet trotzdem
    // Erfolg. Erst der Vergleich mit end lehnt Eingaben wie "12abc" ab.
    return error == std::errc() && stop == end;
}

} // namespace

namespace ByteConverter {

std::string toHex(std::uint8_t value)
{
    constexpr char digits[] = "0123456789ABCDEF";

    // Ein Byte hat zwei Nibbles (je 4 Bit), jedes ergibt genau eine HEX-Ziffer.
    // value >> 4 holt das obere Nibble, value & 0x0F maskiert das untere.
    return {digits[value >> 4], digits[value & 0x0F]};
}

std::string toBinary(std::uint8_t value)
{
    std::string bits(kBitsPerByte, '0');
    for (int i = 0; i < kBitsPerByte; ++i) {
        // Das höchstwertige Bit (Bit 7) steht links im Text. Die Maske läuft
        // deshalb von Bit 7 (i = 0) bis Bit 0 (i = 7).
        const int mask = 1 << (kBitsPerByte - 1 - i);
        if ((value & mask) != 0) {
            bits[i] = '1';
        }
    }
    return bits;
}

char toPrintable(std::uint8_t value)
{
    // Steuerzeichen wie '\n' oder '\t' würden die Tabelle zerschießen.
    // Bytes ab 0x80 sind kein ASCII mehr und je nach Konsole unklar.
    // Beides wird deshalb als Punkt angezeigt, wie in üblichen Hex-Editoren.
    const bool printable = value >= kFirstPrintable && value <= kLastPrintable;
    return printable ? static_cast<char>(value) : '.';
}

ByteFormat parseFormat(std::string_view text)
{
    if (text == "h") {
        return ByteFormat::Hex;
    }
    if (text == "b") {
        return ByteFormat::Binary;
    }
    if (text == "c") {
        return ByteFormat::Character;
    }
    throw std::invalid_argument("Unbekannte Form. Erlaubt sind h (HEX), b (BIN) und c (Zeichen).");
}

std::uint8_t parseByte(std::string_view text, ByteFormat format)
{
    std::uint8_t value = 0;

    switch (format) {
    case ByteFormat::Hex: {
        // Ein Byte hat höchstens zwei HEX-Ziffern. Längere Eingaben wie "00FF"
        // lehnt die Längenprüfung ab, auch wenn der Wert passen würde.
        const std::string_view digits = hasHexPrefix(text) ? text.substr(2) : text;
        if (digits.size() > 2 || !parseNumber(digits, 16, value)) {
            throw std::invalid_argument("HEX-Wert braucht 1 bis 2 Ziffern (0-9, A-F), z. B. 4F.");
        }
        return value;
    }
    case ByteFormat::Binary:
        if (text.size() > kBitsPerByte || !parseNumber(text, 2, value)) {
            throw std::invalid_argument("BIN-Wert braucht 1 bis 8 Stellen aus 0 und 1, z. B. 01001111.");
        }
        return value;
    case ByteFormat::Character:
        // Umlaute sind je nach Konsole 1 Byte (Codepage) oder 2 Bytes (UTF-8).
        // Nur druckbares ASCII ist überall eindeutig genau ein Byte.
        // Der Cast auf uint8_t ist nötig, weil char signed sein kann.
        if (text.size() != 1 || static_cast<std::uint8_t>(text[0]) < kFirstPrintable
            || static_cast<std::uint8_t>(text[0]) > kLastPrintable) {
            throw std::invalid_argument("Zeichen-Wert braucht genau ein ASCII-Zeichen. "
                                        "Andere Bytes bitte in HEX oder BIN eingeben.");
        }
        return static_cast<std::uint8_t>(text[0]);
    }
    // Wird nur bei einem ungültigen Enum-Wert erreicht. Ohne diese Zeile
    // warnt der Compiler, dass die Funktion keinen Wert zurückgibt.
    throw std::invalid_argument("Unbekannte Eingabeform.");
}

std::size_t parseAddress(std::string_view text)
{
    const bool isHex = hasHexPrefix(text);
    const std::string_view digits = isHex ? text.substr(2) : text;

    std::size_t address = 0;
    if (!parseNumber(digits, isHex ? 16 : 10, address)) {
        throw std::invalid_argument("Adresse ist ungültig. Beispiele: 31 (dezimal) oder 0x1F (HEX).");
    }
    return address;
}

} // namespace ByteConverter
