#ifndef __TEKTRONIX_4014_STREAM_PARSER__
#define __TEKTRONIX_4014_STREAM_PARSER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014Segment.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014Text.h"

/**
A Tektronix 4014 without screen: decodes the bytes that a program sends to
the terminal and keeps what would be stored on it. It serves to check the
output of `Tektronix4014Encoder` without a terminal.

It follows the behavior of the Tek window of `xterm`: the characters move
the same registers that hold the address, and erasing the page changes to
alpha mode. Only the sequences of the encoder are understood; the rest is
counted by `getNumberOfInvalidBytes`.
*/
class Tektronix4014StreamParser {
private:
    enum class State { ALPHA, GRAPH, ESCAPE, CONTROL_SEQUENCE };

    State state;
    // Mode to return to after an escape sequence
    State mode;
    // Address registers
    int x;
    int y;
    // True after the first address of a chain, with the beam on (beamX, beamY)
    bool beamOn;
    int beamX;
    int beamY;
    // Low Y bytes received in the current address
    int numberOfLowYBytes;
    Tektronix4014LineType lineType;
    Tektronix4014CharacterSize characterSize;
    java::ArrayList<Tektronix4014Segment> segments;
    java::ArrayList<Tektronix4014Text> texts;
    // Text in progress
    java::String text;
    int textX;
    int textY;
    int numberOfErases;
    int numberOfGraphicInputRequests;
    int numberOfPositionRequests;
    int numberOfInvalidBytes;
    bool tekMode;
    int controlSequencePosition;

    void finishText();
    void parseControl(int value);
    void parseEscape(int value);
    void parseControlSequence(int value);
    void parseAlpha(int value);
    void parseAddress(int value);

public:
    Tektronix4014StreamParser();

    /// Decodes the next byte, from 0 to 255.
    void parse(int value);
    /// Decodes several bytes.
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void parse(const unsigned char* bytesRef, int length);

    /// @return the lines drawn since the last erase, in order
    const java::ArrayList<Tektronix4014Segment>& getSegments() const { return segments; }
    /// @return the texts written since the last erase, in order
    const java::ArrayList<Tektronix4014Text>& getTexts();
    int getNumberOfErases() const { return numberOfErases; }
    int getNumberOfGraphicInputRequests() const { return numberOfGraphicInputRequests; }
    int getNumberOfPositionRequests() const { return numberOfPositionRequests; }
    int getNumberOfInvalidBytes() const { return numberOfInvalidBytes; }
    /// @return true between the sequences that enter and leave the Tek window
    bool isTekMode() const { return tekMode; }
};

#endif
