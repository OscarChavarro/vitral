#ifndef __TEK_4014_PAGE__
#define __TEK_4014_PAGE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayOutput.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014Encoder.h"

class SketchpadShell;

/**
The page of a Tektronix 4014: the scope in the middle, the menu at the left
and, at the right, more menu and the text of the status.

What is drawn stays: new strokes and new lines of status are added, and all
the page is drawn again only when a stroke disappears, or when there is no
more place for the status.
*/
class Tek4014Page : public SketchpadDisplayOutput {
  private:
    Tektronix4014Encoder &encoder;
    SketchpadOutputCapabilities capabilities;
    bool textNeeded;
    // Of the status: the first free row, and what was written the last time
    int freeRow;
    int messageRow;
    java::ArrayList<java::String> shownStatus;

    static int getRowY(int row);
    void drawMenu();
    void writeCells(const java::String &text, int row, int firstCell);
    bool writeStatus(const java::ArrayList<java::String> &lines);

  public:
    explicit Tek4014Page(Tektronix4014Encoder &inEncoder);

    const SketchpadOutputCapabilities &getCapabilities() const override { return capabilities; }
    void present(const SketchpadDisplayFile &file, const SketchpadDisplayChange &change) override;
    /**
    Writes the menu, if the page is new, and the status that changed
    @return false if the page is full, and has to be presented again
    */
    bool writeTexts(SketchpadShell &shell);
    /** @return the action at an address, in the margins; -1 for none */
    static int findAction(int x, int y);
};

#endif
