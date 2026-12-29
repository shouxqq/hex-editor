/**
 * @file    EditorApp.h
 * @brief   Steuerung des Editors: Datei öffnen, Befehle lesen und ausführen.
 *
 * EditorApp verbindet die anderen drei Module. Sie liest Befehle, ruft
 * ByteConverter, FileBuffer und PageView auf und gibt Ergebnis oder
 * Fehlermeldung aus.
 *
 * Ablauf: Der Dateipfad kommt als Startparameter oder wird abgefragt.
 * Danach läuft die Hauptschleife: Seite zeigen, Befehl lesen, ausführen.
 * Fehler aus den anderen Modulen kommen als Exceptions an und werden hier
 * zentral abgefangen und angezeigt.
 *
 * Grenzen:
 *  - Keine Suche und kein Redo.
 *  - Pro Befehl wird genau ein Byte geändert.
 *  - Keine grafische Oberfläche, keine Steuerung mit Pfeiltasten.
 */

#ifndef EDITORAPP_H
#define EDITORAPP_H

#include "FileBuffer.h"
#include "PageView.h"

#include <istream>
#include <ostream>
#include <string>

/**
 * @brief Hauptklasse des Programms.
 *
 * Besitzt FileBuffer und PageView. Ein- und Ausgabe werden als Streams
 * übergeben statt fest std::cin/std::cout zu nutzen. Dadurch können die
 * Tests eine komplette Sitzung mit stringstreams abspielen.
 */
class EditorApp {
public:
    /**
     * @param in  Quelle der Eingaben (im Programm std::cin).
     * @param out Ziel der Ausgaben (im Programm std::cout).
     * @note Beide Streams werden als Referenz gespeichert und müssen länger
     *       leben als die EditorApp.
     */
    EditorApp(std::istream& in, std::ostream& out);

    /**
     * @brief Führt eine komplette Sitzung aus, vom Öffnen bis zum Beenden.
     * @param startPath Pfad aus dem Terminal-Argument, leer wenn keins da ist.
     * @return false, wenn gar keine Datei geöffnet wurde, sonst true.
     */
    bool run(const std::string& startPath);

private:
    /**
     * @brief Lädt die Datei. Fragt so lange nach einem Pfad, bis es klappt.
     * @param path Erster Versuch, darf leer sein. Als Kopie übergeben, weil
     *             die Funktion ihn bei einem Fehler überschreibt.
     * @return false, wenn der Benutzer nichts eingibt oder die Eingabe endet.
     */
    bool openFile(std::string path);

    /**
     * @brief Führt eine Befehlszeile aus.
     *
     * Fängt alle Exceptions ab und gibt sie als Meldung aus. Eine Fehleingabe
     * beendet das Programm also nie.
     *
     * @param line Die eingegebene Zeile.
     * @return false, wenn das Programm enden soll.
     */
    bool execute(const std::string& line);

    /**
     * @brief Befehl e: überschreibt ein Byte.
     * @param arguments Rest der Zeile, Aufbau "<Adresse> <h|b|c> <Wert>".
     * @throws std::invalid_argument Adresse, Form oder Wert ungültig.
     * @throws std::out_of_range     Adresse liegt hinter dem Dateiende.
     */
    void editByte(std::string arguments);

    /**
     * @brief Fragt beim Beenden nach, wenn es ungespeicherte Änderungen gibt.
     * @return true, wenn das Programm enden darf.
     * @throws std::runtime_error Speichern ist fehlgeschlagen.
     */
    bool confirmQuit();

    /// Gibt die aktuelle Seite aus.
    void showPage();

    /// Gibt die Befehlsübersicht aus.
    void showHelp();

    /**
     * @brief Zeigt einen Prompt und liest eine Zeile.
     * @param prompt Angezeigter Text.
     * @param line   Bekommt die Eingabe.
     * @return false am Ende der Eingabe (EOF, z. B. Strg+Z oder Ende der Testdaten).
     */
    bool readLine(const std::string& prompt, std::string& line);

    std::istream& in_;
    std::ostream& out_;
    // Reihenfolge ist wichtig: Member werden in Deklarationsreihenfolge
    // gebaut. buffer_ muss vor view_ existieren, weil view_ darauf verweist.
    FileBuffer buffer_;
    PageView view_;
};

#endif // EDITORAPP_H
