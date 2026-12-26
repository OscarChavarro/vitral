#ifndef __TEKTRONIX_4014_GRAPHIC_INPUT_REPORT__
#define __TEKTRONIX_4014_GRAPHIC_INPUT_REPORT__

#include "vsdk/toolkit/render/tektronix4014/Tektronix4014PointerButton.h"

/**
A report of the graphic input mode of a Tektronix 4014: a position, and the
key or the mouse button that sent it. A report without key and without
button is the answer to a request of position, or comes from a key out of
the ASCII code.
*/
class Tektronix4014GraphicInputReport {
public:
    static constexpr int NO_KEY = -1;

private:
    int keyCode;
    Tektronix4014PointerButton button;
    bool shiftDown;
    int x;
    int y;

public:
    Tektronix4014GraphicInputReport()
        : keyCode(NO_KEY), button(Tektronix4014PointerButton::NONE), shiftDown(false), x(0), y(0) {}
    Tektronix4014GraphicInputReport(int key, Tektronix4014PointerButton pointerButton,
                                    bool shift, int positionX, int positionY)
        : keyCode(key), button(pointerButton), shiftDown(shift), x(positionX), y(positionY) {}

    bool hasKey() const { return keyCode != NO_KEY; }
    /// @return the ASCII code of the key, or `NO_KEY`
    int getKeyCode() const { return keyCode; }
    Tektronix4014PointerButton getButton() const { return button; }
    /// @return true if the shift key was down with the button (always false for keys)
    bool isShiftDown() const { return shiftDown; }
    /// @return column in 12 bit units, a multiple of 4: reports have 10 bits
    int getX() const { return x; }
    /// @return row in 12 bit units from the bottom, a multiple of 4
    int getY() const { return y; }
};

#endif
