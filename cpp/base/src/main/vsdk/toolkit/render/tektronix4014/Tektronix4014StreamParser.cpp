#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014ScopeMapping.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014StreamParser.h"

namespace {
const int ETX = 0x03;
const int ENQ = 0x05;
const int FF = 0x0C;
const int SUB = 0x1A;
const int ESC = 0x1B;
const int GS = 0x1D;
const int US = 0x1F;
const int HOME_Y = 3072;
/// What follows ESC [ in the sequence that enters the Tek window
const char ENTER_TEK_MODE[] = "?38h";
const int ENTER_TEK_MODE_LENGTH = 4;
}

Tektronix4014StreamParser::Tektronix4014StreamParser()
    : state(State::ALPHA), mode(State::ALPHA), x(0), y(HOME_Y), beamOn(false), beamX(0), beamY(0),
      numberOfLowYBytes(0), lineType(Tektronix4014LineType::SOLID), characterSize(Tektronix4014CharacterSize::LARGE),
      text(""), textX(0), textY(0), numberOfErases(0), numberOfGraphicInputRequests(0),
      numberOfPositionRequests(0), numberOfInvalidBytes(0), tekMode(false), controlSequencePosition(0)
{
}

void Tektronix4014StreamParser::finishText()
{
    if ( text.length() > 0 ) {
        texts.add(Tektronix4014Text(textX, textY, characterSize, text));
        text = java::String("");
    }
}

const java::ArrayList<Tektronix4014Text>& Tektronix4014StreamParser::getTexts()
{
    finishText();
    return texts;
}

void Tektronix4014StreamParser::parse(const unsigned char* bytesRef, int length)
{
    for ( int i = 0; i < length; i++ ) {
        parse(bytesRef[i]);
    }
}

void Tektronix4014StreamParser::parse(int value)
{
    if ( state == State::ESCAPE ) {
        parseEscape(value);
    }
    else if ( state == State::CONTROL_SEQUENCE ) {
        parseControlSequence(value);
    }
    else if ( value < 0x20 ) {
        parseControl(value);
    }
    else if ( value >= 0x7F && (state == State::ALPHA || value > 0x7F) ) {
        numberOfInvalidBytes++;
    }
    else if ( state == State::ALPHA ) {
        parseAlpha(value);
    }
    else {
        parseAddress(value);
    }
}

void Tektronix4014StreamParser::parseControl(int value)
{
    finishText();
    // An incomplete address is lost
    numberOfLowYBytes = 0;
    switch ( value ) {
      case ESC:
        state = State::ESCAPE;
        break;
      case GS:
        state = State::GRAPH;
        mode = State::GRAPH;
        beamOn = false;
        break;
      case US:
        state = State::ALPHA;
        mode = State::ALPHA;
        break;
      default:
        numberOfInvalidBytes++;
        break;
    }
}

void Tektronix4014StreamParser::parseEscape(int value)
{
    state = mode;
    if ( value >= Tektronix4014LineTypeUtil::FIRST_CODE &&
         value < Tektronix4014LineTypeUtil::FIRST_CODE + Tektronix4014LineTypeUtil::NUMBER_OF_TYPES ) {
        lineType = static_cast<Tektronix4014LineType>(value - Tektronix4014LineTypeUtil::FIRST_CODE);
        return;
    }
    if ( value >= Tektronix4014CharacterSizeUtil::FIRST_CODE && value <
         Tektronix4014CharacterSizeUtil::FIRST_CODE + Tektronix4014CharacterSizeUtil::NUMBER_OF_SIZES ) {
        characterSize = static_cast<Tektronix4014CharacterSize>(
            value - Tektronix4014CharacterSizeUtil::FIRST_CODE);
        return;
    }
    switch ( value ) {
      case FF:
        segments.clear();
        texts.clear();
        numberOfErases++;
        x = 0;
        y = HOME_Y;
        state = State::ALPHA;
        mode = State::ALPHA;
        break;
      case SUB:
        numberOfGraphicInputRequests++;
        break;
      case ENQ:
        numberOfPositionRequests++;
        break;
      case ETX:
        tekMode = false;
        break;
      case '[':
        state = State::CONTROL_SEQUENCE;
        controlSequencePosition = 0;
        break;
      default:
        numberOfInvalidBytes++;
        break;
    }
}

void Tektronix4014StreamParser::parseControlSequence(int value)
{
    if ( value != ENTER_TEK_MODE[controlSequencePosition] ) {
        numberOfInvalidBytes++;
        state = mode;
        return;
    }
    controlSequencePosition++;
    if ( controlSequencePosition == ENTER_TEK_MODE_LENGTH ) {
        tekMode = true;
        state = mode;
    }
}

void Tektronix4014StreamParser::parseAlpha(int value)
{
    const char character[2] = { static_cast<char>(value), '\0' };

    if ( text.length() == 0 ) {
        textX = x;
        textY = y;
    }
    text = text + java::String(character);
    x += Tektronix4014CharacterSizeUtil::getWidth(characterSize);
    if ( x >= Tektronix4014ScopeMapping::PAGE_WIDTH ) {
        // The terminal continues in the next line
        finishText();
        x = 0;
        y -= Tektronix4014CharacterSizeUtil::getHeight(characterSize);
        if ( y < 0 ) {
            y = HOME_Y;
        }
    }
}

void Tektronix4014StreamParser::parseAddress(int value)
{
    int bits = value & 0x1F;

    if ( value >= 0x60 ) {
        if ( numberOfLowYBytes > 0 ) {
            // The previous one had the two lower bits of each coordinate
            int extraBits = (y >> 2) & 0x1F;
            x = (x & ~3) | (extraBits & 3);
            y = (y & ~3) | ((extraBits >> 2) & 3);
        }
        y = (y & ~(0x1F << 2)) | (bits << 2);
        numberOfLowYBytes++;
    }
    else if ( value < 0x40 ) {
        if ( numberOfLowYBytes > 0 ) {
            x = (x & ~(0x1F << 7)) | (bits << 7);
        }
        else {
            y = (y & ~(0x1F << 7)) | (bits << 7);
        }
    }
    else {
        x = (x & ~(0x1F << 2)) | (bits << 2);
        numberOfLowYBytes = 0;
        if ( beamOn ) {
            segments.add(Tektronix4014Segment(beamX, beamY, x, y, lineType));
        }
        beamOn = true;
        beamX = x;
        beamY = y;
    }
}
