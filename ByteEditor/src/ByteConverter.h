/**
 * @file    ByteConverter.h
 * @brief   Umwandlung zwischen Byte-Werten und Text (HEX, BIN, Zeichen).
 *
 * Zwei Richtungen:
 *  - Anzeige: ein Byte wird zu "4F", "01001111" oder 'O' (für PageView).
 *  - Eingabe: Text vom Benutzer wird geprüft und zu Adresse oder Byte
 *    (für EditorApp).
 *
 * Alle Funktionen sind zustandslos. Ungültige Eingaben werfen
 * std::invalid_argument. Die Meldung ist so formuliert, dass EditorApp sie
 * direkt anzeigen kann.
 *
 * Grenzen:
 *  - Nur einzelne Bytes, keine 16-/32-Bit-Werte und kein UTF-8.
 *  - Zeichen-Eingabe nur für druckbares ASCII (0x20 bis 0x7E). Alle anderen
 *    Werte gibt man in HEX oder BIN ein.
 */

#ifndef BYTECONVERTER_H
#define BYTECONVERTER_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

/// Die drei Formen, in denen ein neuer Byte-Wert eingegeben werden kann.
enum class ByteFormat { Hex, Binary, Character };

/**
 * @brief Freie Funktionen zur Konvertierung.
 *
 * Bewusst ein Namespace und keine Klasse: Es gibt keinen Zustand, den sich
 * die Funktionen teilen müssten.
 */
namespace ByteConverter {

/**
 * @brief Byte als genau zwei HEX-Ziffern, z. B. 79 -> "4F".
 */
std::string toHex(std::uint8_t value);

/**
 * @brief Byte als 8-Bit-Muster, z. B. 79 -> "01001111".
 */
std::string toBinary(std::uint8_t value);

/**
 * @brief Zeichen für die Zeichen-Spalte der Tabelle.
 * @return Das ASCII-Zeichen, bei nicht druckbaren Bytes ein '.'.
 */
char toPrintable(std::uint8_t value);

/**
 * @brief Liest das Kürzel der Eingabeform.
 * @param text "h" (HEX), "b" (BIN) oder "c" (Zeichen).
 * @throws std::invalid_argument bei jedem anderen Text.
 */
ByteFormat parseFormat(std::string_view text);

/**
 * @brief Liest einen neuen Byte-Wert in der gewählten Form.
 * @param text   Eingabe, z. B. "4F", "0x4F", "01001111" oder "O".
 * @param format Form, in der text gelesen wird.
 * @return Der Wert als Byte.
 * @throws std::invalid_argument bei ungültiger Eingabe oder zu großem Wert.
 */
std::uint8_t parseByte(std::string_view text, ByteFormat format);

/**
 * @brief Liest eine Adresse, dezimal ("31") oder hexadezimal ("0x1F").
 * @return Der Offset. Ob er innerhalb der Datei liegt, prüft erst FileBuffer.
 * @throws std::invalid_argument bei ungültiger Eingabe oder Überlauf.
 */
std::size_t parseAddress(std::string_view text);

} // namespace ByteConverter

#endif // BYTECONVERTER_H
