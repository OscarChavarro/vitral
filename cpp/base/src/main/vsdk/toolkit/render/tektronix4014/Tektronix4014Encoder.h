#ifndef __TEKTRONIX_4014_ENCODER__
#define __TEKTRONIX_4014_ENCODER__

#include "java/lang/String.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014CharacterSize.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014LineType.h"

namespace java {
class OutputStream;
}

/**
Writes drawings as the bytes that a Tektronix 4014 terminal, or the Tek
window of `xterm`, understands. It knows nothing about terminals: the bytes
go to a stream, that can be a `java::ByteArrayOutputStream`.

Coordinates are always 12 bit addresses (`Tektronix4014ScopeMapping`):
x from 0 to 4095, y from 0 to 3119 upwards. With 10 bit addresses the encoder
rounds them to the grid of 1024 x 780, for terminals that lack the others (a
4014 may show them up to 3 units away after a text). What is out of the page
is clipped.

The bytes of an address that did not change are omitted, and a line that
starts where the previous one ended continues it.

The screen stores what it receives: only `erasePage` removes it. The write
through mode is not offered, since `xterm` stores its lines too.

Drawing, writing a text or erasing the page ends the graphic input mode of
`xterm`: see `isGraphicInputRequested`.
*/
class Tektronix4014Encoder {
private:
    static constexpr int UNKNOWN = -1;

    /// BORROW: stream given in the constructor; must outlive this object; never deleted here.
    java::OutputStream* outputRef;
    bool highResolution;

    // Last address bytes in the registers of the terminal, or UNKNOWN
    int highY;
    int extraBits;
    int lowY;
    int highX;

    // True while the terminal is in graph mode with the beam on (beamX, beamY)
    bool chainActive;
    int beamX;
    int beamY;

    Tektronix4014LineType lineType;
    Tektronix4014CharacterSize characterSize;
    // Codes that the terminal has now, or UNKNOWN
    int currentLineTypeCode;
    int currentCharacterSizeCode;

    bool graphicInputRequested;

    void writeEscape(int code);
    void forgetAddress();
    void forgetTerminalState();
    int quantize(int value, int limit) const;
    void writeAddress(int x, int y);
    void moveBeam(int x, int y);

public:
    /**
    @param streamRef receives the bytes
    @param use12Bits true for 12 bit addresses, false for the 10 bit
    addresses of the terminals without them
    */
    /// BORROW: `streamRef`: must outlive this object; never deleted here.
    explicit Tektronix4014Encoder(java::OutputStream* streamRef, bool use12Bits = true);
    Tektronix4014Encoder(const Tektronix4014Encoder&) = delete;
    Tektronix4014Encoder& operator=(const Tektronix4014Encoder&) = delete;

    bool isHighResolution() const { return highResolution; }

    /**
    Changes `xterm` from its text window to its Tek window. If it was already
    there (`xterm -t`) the sequence appears as text: call `erasePage` next.
    */
    void enterTekMode();

    /// Returns `xterm` to its text window, and ends a pending graphic input.
    void leaveTekMode();

    /// Erases the full page, the only erase of a storage tube.
    void erasePage();

    /// Type of the lines drawn from now on. Solid at the start.
    void setLineType(Tektronix4014LineType type) { lineType = type; }
    Tektronix4014LineType getLineType() const { return lineType; }

    /// Size of the texts drawn from now on. Large at the start.
    void setCharacterSize(Tektronix4014CharacterSize size) { characterSize = size; }
    Tektronix4014CharacterSize getCharacterSize() const { return characterSize; }

    /// Draws a line. If both ends are the same address, draws a point.
    void drawLine(int x0, int y0, int x1, int y1);

    /**
    Draws the lines between consecutive points; a point if there is only one.
    @param pointsRef x and y of each point, one after the other
    @param numberOfPoints number of points (pairs of values)
    */
    /// BORROW: `pointsRef`: valid during the call; never deleted here.
    void drawPolyline(const int* pointsRef, int numberOfPoints);

    /**
    Writes a text with the characters of the terminal.
    Characters out of printable ASCII become spaces. Those that do not fit
    before the right side of the page are dropped, and nothing is written if
    the position is out of the page.
    @param x left side of the first character
    @param y base of the characters
    */
    void drawText(int x, int y, const java::String& text);

    /**
    Starts the graphic input mode: the terminal shows its crosshair, and
    sends one report with the next key or button (see
    `Tektronix4014GraphicInputDecoder`). Each report ends the mode.
    */
    void requestGraphicInput();

    /**
    Asks for a position: that of the crosshair in the graphic input mode,
    that `xterm` ends with the answer, or the one of the beam out of it.
    */
    void requestPosition();

    /**
    @return true if the last request of graphic input is still valid as far as
    this encoder knows: false after drawing, erasing or `requestPosition`, and
    then the application has to request it again
    */
    bool isGraphicInputRequested() const { return graphicInputRequested; }

    /// To call when the report arrives, since the encoder does not see it.
    void graphicInputReceived() { graphicInputRequested = false; }

    /// Flushes the stream.
    void flush();
};

#endif
