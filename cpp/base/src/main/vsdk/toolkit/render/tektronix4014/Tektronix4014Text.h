#ifndef __TEKTRONIX_4014_TEXT__
#define __TEKTRONIX_4014_TEXT__

#include "java/lang/String.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014CharacterSize.h"

/**
A text stored on the screen of a Tektronix 4014. The position is that of the
lower left corner of its first character, in 12 bit addresses.
*/
class Tektronix4014Text {
private:
    int x;
    int y;
    Tektronix4014CharacterSize size;
    java::String text;

public:
    Tektronix4014Text() : x(0), y(0), size(Tektronix4014CharacterSize::LARGE), text("") {}
    Tektronix4014Text(int startX, int startY, Tektronix4014CharacterSize characterSize,
                      const java::String& characters)
        : x(startX), y(startY), size(characterSize), text(characters) {}

    int getX() const { return x; }
    int getY() const { return y; }
    Tektronix4014CharacterSize getSize() const { return size; }
    const java::String& getText() const { return text; }
};

#endif
