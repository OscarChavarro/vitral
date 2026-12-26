#ifndef __TEKTRONIX_4014_GRAPHIC_INPUT_DECODER__
#define __TEKTRONIX_4014_GRAPHIC_INPUT_DECODER__

#include "vsdk/toolkit/render/tektronix4014/Tektronix4014GraphicInputExpectation.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014GraphicInputReport.h"

/**
Decodes the answers of a Tektronix 4014 terminal, or of the Tek window of
`xterm`, to the requests of `Tektronix4014Encoder`.

The bytes of the answers have no mark that tells them apart from typed
text, so the caller says with `expect` what it requested. A position is
4 bytes with 5 bits each: high X, low X, high Y, low Y. In a graphic input
report the code of the key goes before; `xterm` sends the mouse buttons as
the letters l, m, r (upper case with shift) plus 128.

A byte that can not be part of the expected answer discards the incomplete
one, and starts a new report if it can be the code of a key.
*/
class Tektronix4014GraphicInputDecoder {
private:
    static constexpr int POSITION_BYTES = 4;
    static constexpr int NO_CODE = -1;

    Tektronix4014GraphicInputExpectation expectation;
    // Code of the key or button, or status, received before the position
    int code;
    bool codeIsStatus;
    int position[POSITION_BYTES];
    int numberOfPositionBytes;
    int terminatorLength;
    int pendingTerminators;
    int status;
    Tektronix4014GraphicInputReport report;

    void discardPartialReport();
    void startReport(int value);
    void finishReport();

public:
    Tektronix4014GraphicInputDecoder();

    /**
    Tells the decoder which request was sent. Discards an incomplete answer.
    */
    void expect(Tektronix4014GraphicInputExpectation newExpectation);

    /// @return what is expected now; `NOTHING` after each complete report
    Tektronix4014GraphicInputExpectation getExpectation() const { return expectation; }

    /**
    Number of bytes that the terminal adds after each report: 0 for `xterm`
    (the default), 1 for CR, 2 for CR EOT. Terminators are ignored in any case
    if they come before the next `expect`; with this value they are also
    ignored after it, when they could be the return key.
    */
    void setTerminatorLength(int numberOfBytes);

    /**
    @param value next byte from the terminal, from 0 to 255
    @return true if the byte completes a report, that `getReport` gives. The
    decoder then expects nothing, as the terminal left the graphic input mode
    */
    bool feed(int value);

    /// @return the last complete report
    const Tektronix4014GraphicInputReport& getReport() const { return report; }

    /// @return the last status byte of `STATUS_AND_POSITION`, 0 if none
    int getStatus() const { return status; }

    /// @return true if a report started and is not complete
    bool hasPartialReport() const { return code != NO_CODE || numberOfPositionBytes > 0; }
};

#endif
