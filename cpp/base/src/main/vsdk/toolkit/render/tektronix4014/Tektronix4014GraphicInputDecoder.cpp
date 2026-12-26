#include "vsdk/toolkit/render/tektronix4014/Tektronix4014GraphicInputDecoder.h"

namespace {
const int EOT = 0x04;
const int CR = 0x0D;
const int BUTTON_FLAG = 0x80;

bool isPositionByte(int value)
{
    return value >= 0x20 && value <= 0x3F;
}
}

Tektronix4014GraphicInputDecoder::Tektronix4014GraphicInputDecoder()
    : expectation(Tektronix4014GraphicInputExpectation::NOTHING), code(NO_CODE), codeIsStatus(false),
      position(), numberOfPositionBytes(0), terminatorLength(0), pendingTerminators(0), status(0)
{
}

void Tektronix4014GraphicInputDecoder::discardPartialReport()
{
    code = NO_CODE;
    codeIsStatus = false;
    numberOfPositionBytes = 0;
}

void Tektronix4014GraphicInputDecoder::expect(Tektronix4014GraphicInputExpectation newExpectation)
{
    discardPartialReport();
    expectation = newExpectation;
}

void Tektronix4014GraphicInputDecoder::setTerminatorLength(int numberOfBytes)
{
    terminatorLength = numberOfBytes;
    pendingTerminators = 0;
}

/**
Takes the first byte of an answer.
*/
void Tektronix4014GraphicInputDecoder::startReport(int value)
{
    switch ( expectation ) {
      case Tektronix4014GraphicInputExpectation::GRAPHIC_INPUT:
        code = value;
        break;
      case Tektronix4014GraphicInputExpectation::CROSSHAIR_POSITION:
        if ( isPositionByte(value) ) {
            position[numberOfPositionBytes++] = value;
        }
        else {
            // A key was faster than the request of the position
            code = value;
        }
        break;
      case Tektronix4014GraphicInputExpectation::STATUS_AND_POSITION:
        if ( isPositionByte(value) ) {
            code = value;
            codeIsStatus = true;
        }
        break;
      case Tektronix4014GraphicInputExpectation::NOTHING: default:
        break;
    }
}

void Tektronix4014GraphicInputDecoder::finishReport()
{
    int x = ((position[0] & 0x1F) << 7) | ((position[1] & 0x1F) << 2);
    int y = ((position[2] & 0x1F) << 7) | ((position[3] & 0x1F) << 2);
    int keyCode = Tektronix4014GraphicInputReport::NO_KEY;
    Tektronix4014PointerButton button = Tektronix4014PointerButton::NONE;
    bool shiftDown = false;

    if ( codeIsStatus ) {
        status = code;
    }
    else if ( code >= BUTTON_FLAG ) {
        int letter = code & ~BUTTON_FLAG;
        switch ( letter ) {
          case 'l': case 'L': button = Tektronix4014PointerButton::LEFT; break;
          case 'm': case 'M': button = Tektronix4014PointerButton::MIDDLE; break;
          case 'r': case 'R': button = Tektronix4014PointerButton::RIGHT; break;
          default: break;
        }
        shiftDown = button != Tektronix4014PointerButton::NONE && letter < 'a';
    }
    else if ( code != NO_CODE ) {
        keyCode = code;
    }
    report = Tektronix4014GraphicInputReport(keyCode, button, shiftDown, x, y);
    pendingTerminators = terminatorLength;
    expect(Tektronix4014GraphicInputExpectation::NOTHING);
}

bool Tektronix4014GraphicInputDecoder::feed(int value)
{
    if ( pendingTerminators > 0 ) {
        if ( value == CR || value == EOT ) {
            pendingTerminators--;
            return false;
        }
        pendingTerminators = 0;
    }
    if ( value < 0 || value > 0xFF ) {
        return false;
    }
    if ( !hasPartialReport() ) {
        startReport(value);
        return false;
    }
    if ( !isPositionByte(value) ) {
        discardPartialReport();
        startReport(value);
        return false;
    }
    position[numberOfPositionBytes++] = value;
    if ( numberOfPositionBytes < POSITION_BYTES ) {
        return false;
    }
    finishReport();
    return true;
}
