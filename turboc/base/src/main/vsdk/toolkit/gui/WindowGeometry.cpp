#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/gui/WindowGeometry.h"

WindowGeometry::WindowGeometry():
    width(0), height(0), x(0), y(0),
    widthGiven(FALSE), heightGiven(FALSE), xGiven(FALSE), yGiven(FALSE), xNegative(FALSE), yNegative(FALSE)
{
}

WindowGeometry::WindowGeometry(int width, int height):
    width(width), height(height), x(0), y(0),
    widthGiven(TRUE), heightGiven(TRUE), xGiven(FALSE), yGiven(FALSE), xNegative(FALSE), yNegative(FALSE)
{
}

/**
Reads the decimal digits at `*position` (at least one), as XParseGeometry's
ReadInteger without the sign, which the caller has read
*/
BOOLEAN
WindowGeometry::readNumber(const char *text, int *position, int *value) {
    int i = *position;
    int result = 0;
    if ( text[i] < '0' || text[i] > '9' ) {
        return FALSE;
    }
    while ( text[i] >= '0' && text[i] <= '9' ) {
        if ( result > 100000000 ) {
            return FALSE;
        }
        result = result * 10 + (text[i] - '0');
        i++;
    }
    *position = i;
    *value = result;
    return TRUE;
}

BOOLEAN
WindowGeometry::parse(const String &text, WindowGeometry *geometry) {
    const char *s = text.c_str();
    int i = 0;
    WindowGeometry parsed;
    if ( s[i] == '=' ) {
        i++;
    }
    if ( s[i] != '\0' && s[i] != '+' && s[i] != '-' && s[i] != 'x' && s[i] != 'X' ) {
        if ( !readNumber(s, &i, &parsed.width) ) {
            return FALSE;
        }
        parsed.widthGiven = TRUE;
    }
    if ( s[i] == 'x' || s[i] == 'X' ) {
        i++;
        if ( !readNumber(s, &i, &parsed.height) ) {
            return FALSE;
        }
        parsed.heightGiven = TRUE;
    }
    if ( s[i] == '+' || s[i] == '-' ) {
        parsed.xNegative = s[i] == '-';
        i++;
        int offset = 0;
        if ( !readNumber(s, &i, &offset) ) {
            return FALSE;
        }
        parsed.x = parsed.xNegative ? -offset : offset;
        parsed.xGiven = TRUE;
        if ( s[i] == '+' || s[i] == '-' ) {
            parsed.yNegative = s[i] == '-';
            i++;
            if ( !readNumber(s, &i, &offset) ) {
                return FALSE;
            }
            parsed.y = parsed.yNegative ? -offset : offset;
            parsed.yGiven = TRUE;
        }
    }
    if ( s[i] != '\0' || i == 0 || (s[0] == '=' && i == 1) ) {
        return FALSE;
    }
    *geometry = parsed;
    return TRUE;
}

BOOLEAN
WindowGeometry::isWidthGiven() const {
    return widthGiven;
}

BOOLEAN
WindowGeometry::isHeightGiven() const {
    return heightGiven;
}

BOOLEAN
WindowGeometry::isPositionGiven() const {
    return xGiven || yGiven;
}

BOOLEAN
WindowGeometry::isXGiven() const {
    return xGiven;
}

BOOLEAN
WindowGeometry::isYGiven() const {
    return yGiven;
}

BOOLEAN
WindowGeometry::isXNegative() const {
    return xNegative;
}

BOOLEAN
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

String
WindowGeometry::toString() const {
    StringBuilder text;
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

BOOLEAN
WindowGeometry::equals(const WindowGeometry &other) const {
    return widthGiven == other.widthGiven && heightGiven == other.heightGiven
        && xGiven == other.xGiven && yGiven == other.yGiven
        && xNegative == other.xNegative && yNegative == other.yNegative
        && (!widthGiven || width == other.width) && (!heightGiven || height == other.height)
        && (!xGiven || x == other.x) && (!yGiven || y == other.y);
}
