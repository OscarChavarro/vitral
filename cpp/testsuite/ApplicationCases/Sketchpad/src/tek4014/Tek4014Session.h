#ifndef __TEK_4014_SESSION__
#define __TEK_4014_SESSION__

#include "vsdk/toolkit/render/tektronix4014/Tektronix4014Encoder.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014GraphicInputDecoder.h"

#include "tek4014/Tek4014Page.h"

class SketchpadSession;

/**
Sketchpad on a Tektronix 4014: gives the reports of the terminal to the shell,
and keeps the page as the drawing. It neither opens the terminal nor waits, so
the tests use it with recorded bytes.
*/
class Tek4014Session {
  private:
    SketchpadShell &shell;
    Tektronix4014Encoder encoder;
    Tektronix4014GraphicInputDecoder decoder;
    Tek4014Page page;
    /// BORROW: session of the workspace that was presented the last time, only to compare; never deleted here.
    const SketchpadSession *presentedRef;

    void handleReport(const Tektronix4014GraphicInputReport &report);

    Tek4014Session(const Tek4014Session &);
    Tek4014Session &operator=(const Tek4014Session &);

  public:
    /// BORROW: `outputRef`: stream of the terminal; must outlive this object; never deleted here.
    Tek4014Session(SketchpadShell &inShell, java::OutputStream *outputRef, bool highResolution);

    void begin();
    void end();
    /** @param value a byte from the terminal, 0 to 255 */
    void receive(int value);
    /** Draws what changed and, if it is needed, asks for the next report */
    void refresh();
};

#endif
