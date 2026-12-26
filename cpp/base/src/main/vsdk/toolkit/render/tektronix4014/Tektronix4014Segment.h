#ifndef __TEKTRONIX_4014_SEGMENT__
#define __TEKTRONIX_4014_SEGMENT__

#include "vsdk/toolkit/render/tektronix4014/Tektronix4014LineType.h"

/**
A line stored on the screen of a Tektronix 4014, in 12 bit addresses.
*/
class Tektronix4014Segment {
private:
    int startX;
    int startY;
    int endX;
    int endY;
    Tektronix4014LineType lineType;

public:
    Tektronix4014Segment()
        : startX(0), startY(0), endX(0), endY(0), lineType(Tektronix4014LineType::SOLID) {}
    Tektronix4014Segment(int inStartX, int inStartY, int inEndX, int inEndY,
                         Tektronix4014LineType type)
        : startX(inStartX), startY(inStartY), endX(inEndX), endY(inEndY), lineType(type) {}

    int getStartX() const { return startX; }
    int getStartY() const { return startY; }
    int getEndX() const { return endX; }
    int getEndY() const { return endY; }
    Tektronix4014LineType getLineType() const { return lineType; }
};

#endif
