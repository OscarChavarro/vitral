#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/gui/WindowGeometry.h"

WindowGeometry::WindowGeometry():
    width(0), height(0), x(0), y(0),
    widthGiven(false), heightGiven(false), xGiven(false), yGiven(false), xNegative(false), yNegative(false)
{
}

WindowGeometry::WindowGeometry(int width, int height):
    width(width), height(height), x(0), y(0),
    widthGiven(true), heightGiven(true), xGiven(false), yGiven(false), xNegative(false), yNegative(false)
{
}

/**
Reads the decimal digits at `*position` (at least one), as XParseGeometry's
ReadInteger without the sign, which the caller has read
*/
bool
WindowGeometry::readNumber(const char *textRef, int *positionRef, int *valueRef) {
    int i = *positionRef;
    int result = 0;
    if ( textRef[i] < '0' || textRef[i] > '9' ) {
        return false;
    }
    while ( textRef[i] >= '0' && textRef[i] <= '9' ) {
        if ( result > 100000000 ) {
            return false;
        }
        result = result * 10 + (textRef[i] - '0');
        i++;
    }
    *positionRef = i;
    *valueRef = result;
    return true;
}

bool
WindowGeometry::parse(const java::String &text, WindowGeometry *geometryRef) {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sRef = text.c_str();
    int i = 0;
    WindowGeometry parsed;
    if ( sRef[i] == '=' ) {
        i++;
    }
    if ( sRef[i] != '\0' && sRef[i] != '+' && sRef[i] != '-' && sRef[i] != 'x' && sRef[i] != 'X' ) {
        if ( !readNumber(sRef, &i, &parsed.width) ) {
            return false;
        }
        parsed.widthGiven = true;
    }
    if ( sRef[i] == 'x' || sRef[i] == 'X' ) {
        i++;
        if ( !readNumber(sRef, &i, &parsed.height) ) {
            return false;
        }
        parsed.heightGiven = true;
    }
    if ( sRef[i] == '+' || sRef[i] == '-' ) {
        parsed.xNegative = sRef[i] == '-';
        i++;
        int offset = 0;
        if ( !readNumber(sRef, &i, &offset) ) {
            return false;
        }
        parsed.x = parsed.xNegative ? -offset : offset;
        parsed.xGiven = true;
        if ( sRef[i] == '+' || sRef[i] == '-' ) {
            parsed.yNegative = sRef[i] == '-';
            i++;
            if ( !readNumber(sRef, &i, &offset) ) {
                return false;
            }
            parsed.y = parsed.yNegative ? -offset : offset;
            parsed.yGiven = true;
        }
    }
    if ( sRef[i] != '\0' || i == 0 || (sRef[0] == '=' && i == 1) ) {
        return false;
    }
    *geometryRef = parsed;
    return true;
}

bool
WindowGeometry::isWidthGiven() const {
    return widthGiven;
}

bool
WindowGeometry::isHeightGiven() const {
    return heightGiven;
}

bool
WindowGeometry::isPositionGiven() const {
    return xGiven || yGiven;
}

bool
WindowGeometry::isXGiven() const {
    return xGiven;
}

bool
WindowGeometry::isYGiven() const {
    return yGiven;
}

bool
WindowGeometry::isXNegative() const {
    return xNegative;
}

bool
WindowGeometry::isYNegative() const {
    return yNegative;
}

int
WindowGeometry::getWidth() const {
    return width;
}

int
WindowGeometry::getHeight() const {
    return height;
}

int
WindowGeometry::getX() const {
    return x;
}

int
WindowGeometry::getY() const {
    return y;
}

int
WindowGeometry::resolveWidth(int defaultWidth) const {
    return widthGiven ? width : defaultWidth;
}

int
WindowGeometry::resolveHeight(int defaultHeight) const {
    return heightGiven ? height : defaultHeight;
}

int
WindowGeometry::resolveX(int screenWidth, int windowWidth, int defaultX) const {
    if ( !xGiven ) {
        return defaultX;
    }
    return xNegative ? screenWidth - windowWidth + x : x;
}

int
WindowGeometry::resolveY(int screenHeight, int windowHeight, int defaultY) const {
    if ( !yGiven ) {
        return defaultY;
    }
    return yNegative ? screenHeight - windowHeight + y : y;
}

java::String
WindowGeometry::toString() const {
    java::StringBuilder text;
    if ( widthGiven ) {
        text.append(width);
    }
    if ( heightGiven ) {
        text.append('x');
        text.append(height);
    }
    if ( xGiven ) {
        text.append(xNegative ? '-' : '+');
        text.append(xNegative ? -x : x);
    }
    if ( yGiven ) {
        text.append(yNegative ? '-' : '+');
        text.append(yNegative ? -y : y);
    }
    return text.toString();
}

bool
WindowGeometry::equals(const WindowGeometry &other) const {
    return widthGiven == other.widthGiven && heightGiven == other.heightGiven
        && xGiven == other.xGiven && yGiven == other.yGiven
        && xNegative == other.xNegative && yNegative == other.yNegative
        && (!widthGiven || width == other.width) && (!heightGiven || height == other.height)
        && (!xGiven || x == other.x) && (!yGiven || y == other.y);
}
