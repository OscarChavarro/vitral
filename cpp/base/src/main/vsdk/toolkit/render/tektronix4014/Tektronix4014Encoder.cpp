#include <cmath>

#include "java/io/OutputStream.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014Encoder.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014ScopeMapping.h"

namespace {
const int ETX = 0x03;
const int ENQ = 0x05;
const int FF = 0x0C;
const int SUB = 0x1A;
const int ESC = 0x1B;
const int GS = 0x1D;
const int US = 0x1F;

// Tags of the address bytes, each with 5 bits of data
const int HIGH_TAG = 0x20;
const int LOW_X_TAG = 0x40;
const int LOW_Y_TAG = 0x60;
}

Tektronix4014Encoder::Tektronix4014Encoder(java::OutputStream* streamRef, bool use12Bits)
    : outputRef(streamRef), highResolution(use12Bits), highY(UNKNOWN), extraBits(UNKNOWN),
      lowY(UNKNOWN), highX(UNKNOWN), chainActive(false), beamX(0), beamY(0),
      lineType(Tektronix4014LineType::SOLID), characterSize(Tektronix4014CharacterSize::LARGE),
      currentLineTypeCode(UNKNOWN), currentCharacterSizeCode(UNKNOWN), graphicInputRequested(false)
{
}

void Tektronix4014Encoder::writeEscape(int code)
{
    outputRef->write(ESC);
    outputRef->write(code);
}

void Tektronix4014Encoder::forgetAddress()
{
    highY = UNKNOWN;
    extraBits = UNKNOWN;
    lowY = UNKNOWN;
    highX = UNKNOWN;
    chainActive = false;
}

void Tektronix4014Encoder::forgetTerminalState()
{
    forgetAddress();
    currentLineTypeCode = UNKNOWN;
    currentCharacterSizeCode = UNKNOWN;
    graphicInputRequested = false;
}

void Tektronix4014Encoder::enterTekMode()
{
    static const unsigned char SEQUENCE[] = { ESC, '[', '?', '3', '8', 'h' };

    outputRef->write(SEQUENCE, 0, sizeof(SEQUENCE));
    forgetTerminalState();
}

void Tektronix4014Encoder::leaveTekMode()
{
    if ( graphicInputRequested ) {
        // Without it, the next key in the text window would still send a report
        outputRef->write(US);
    }
    writeEscape(ETX);
    forgetTerminalState();
}

void Tektronix4014Encoder::erasePage()
{
    writeEscape(FF);
    forgetTerminalState();
}

/**
@return the nearest address of the grid in use, in 12 bit units
*/
int Tektronix4014Encoder::quantize(int value, int limit) const
{
    if ( highResolution ) {
        return value;
    }
    return java::Math::min((value + 2) / 4, limit / 4 - 1) * 4;
}

/**
Order of the bytes: high Y, extra bits, low Y, high X, low X. Only low X is
always sent, since it executes the address. The terminal takes a byte with
the tag of low Y as the extra bits only if another one follows, and a high
byte as X only after low Y: both need low Y even if it did not change.
*/
void Tektronix4014Encoder::writeAddress(int x, int y)
{
    int newHighY = (y >> 7) & 0x1F;
    int newExtraBits = ((y & 3) << 2) | (x & 3);
    int newLowY = (y >> 2) & 0x1F;
    int newHighX = (x >> 7) & 0x1F;
    bool sendExtraBits = highResolution && newExtraBits != extraBits;
    bool sendHighX = newHighX != highX;

    if ( newHighY != highY ) {
        outputRef->write(HIGH_TAG | newHighY);
    }
    if ( sendExtraBits ) {
        outputRef->write(LOW_Y_TAG | newExtraBits);
    }
    if ( newLowY != lowY || sendExtraBits || sendHighX ) {
        outputRef->write(LOW_Y_TAG | newLowY);
    }
    if ( sendHighX ) {
        outputRef->write(HIGH_TAG | newHighX);
    }
    outputRef->write(LOW_X_TAG | ((x >> 2) & 0x1F));

    highY = newHighY;
    extraBits = newExtraBits;
    lowY = newLowY;
    highX = newHighX;
    beamX = x;
    beamY = y;
}

/**
Enters graph mode and takes the beam to an address without drawing.
*/
void Tektronix4014Encoder::moveBeam(int x, int y)
{
    outputRef->write(GS);
    writeAddress(x, y);
    chainActive = true;
    graphicInputRequested = false;
}

void Tektronix4014Encoder::drawLine(int x0, int y0, int x1, int y1)
{
    double segment[4] = { static_cast<double>(x0), static_cast<double>(y0),
                          static_cast<double>(x1), static_cast<double>(y1) };

    if ( !Tektronix4014ScopeMapping::clipToPage(segment) ) {
        return;
    }

    int address[4];
    for ( int i = 0; i < 4; i++ ) {
        address[i] = quantize(static_cast<int>(std::floor(segment[i] + 0.5)),
            i % 2 == 0 ? Tektronix4014ScopeMapping::PAGE_WIDTH :
            Tektronix4014ScopeMapping::PAGE_HEIGHT);
    }

    int code = Tektronix4014LineTypeUtil::getCode(lineType);
    if ( code != currentLineTypeCode ) {
        writeEscape(code);
        currentLineTypeCode = code;
        chainActive = false;
    }

    bool isPoint = address[0] == address[2] && address[1] == address[3];
    if ( !chainActive || beamX != address[0] || beamY != address[1] ) {
        moveBeam(address[0], address[1]);
    }
    else if ( isPoint ) {
        // The previous line already lit it
        return;
    }
    writeAddress(address[2], address[3]);
}

void Tektronix4014Encoder::drawPolyline(const int* pointsRef, int numberOfPoints)
{
    if ( numberOfPoints == 1 ) {
        drawLine(pointsRef[0], pointsRef[1], pointsRef[0], pointsRef[1]);
    }
    for ( int i = 0; i + 1 < numberOfPoints; i++ ) {
        const int* p = pointsRef + 2 * i;
        drawLine(p[0], p[1], p[2], p[3]);
    }
}

void Tektronix4014Encoder::drawText(int x, int y, const java::String& text)
{
    if ( x < 0 || y < 0 || x >= Tektronix4014ScopeMapping::PAGE_WIDTH ||
         y >= Tektronix4014ScopeMapping::PAGE_HEIGHT ) {
        return;
    }

    int startX = quantize(x, Tektronix4014ScopeMapping::PAGE_WIDTH);
    int startY = quantize(y, Tektronix4014ScopeMapping::PAGE_HEIGHT);
    int available = (Tektronix4014ScopeMapping::PAGE_WIDTH - startX) /
        Tektronix4014CharacterSizeUtil::getWidth(characterSize);
    int n = java::Math::min(static_cast<int>(text.length()), available);
    if ( n <= 0 ) {
        return;
    }

    int code = Tektronix4014CharacterSizeUtil::getCode(characterSize);
    if ( code != currentCharacterSizeCode ) {
        writeEscape(code);
        currentCharacterSizeCode = code;
    }
    moveBeam(startX, startY);
    outputRef->write(US);
    for ( int i = 0; i < n; i++ ) {
        int c = static_cast<unsigned char>(text.charAt(i));
        outputRef->write(c >= 0x20 && c <= 0x7E ? c : ' ');
    }
    // The characters moved the beam, and with it the address registers
    forgetAddress();
}

void Tektronix4014Encoder::requestGraphicInput()
{
    writeEscape(SUB);
    forgetAddress();
    graphicInputRequested = true;
}

void Tektronix4014Encoder::requestPosition()
{
    writeEscape(ENQ);
    forgetAddress();
    graphicInputRequested = false;
}

void Tektronix4014Encoder::flush()
{
    outputRef->flush();
}
