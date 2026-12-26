#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014ScopeMapping.h"

namespace {
/// Addresses from the center of the square to a side
const double HALF_SIDE = (Tektronix4014ScopeMapping::SQUARE_SIZE - 1) / 2.0;
}

Tektronix4014ScopeMapping::Tektronix4014ScopeMapping()
{
}

int Tektronix4014ScopeMapping::toSquareOffset(double value)
{
    if ( !(value > -1.0) ) {
        return 0;
    }
    if ( value >= 1.0 ) {
        return SQUARE_SIZE - 1;
    }
    return static_cast<int>(std::floor((value + 1.0) * HALF_SIDE + 0.5));
}

int Tektronix4014ScopeMapping::toAddressX(double x)
{
    return SQUARE_LEFT + toSquareOffset(x);
}

int Tektronix4014ScopeMapping::toAddressY(double y)
{
    return toSquareOffset(y);
}

double Tektronix4014ScopeMapping::toScopeX(int addressX)
{
    return (addressX - SQUARE_LEFT) / HALF_SIDE - 1.0;
}

double Tektronix4014ScopeMapping::toScopeY(int addressY)
{
    return addressY / HALF_SIDE - 1.0;
}

bool Tektronix4014ScopeMapping::isInsideSquare(int addressX, int addressY)
{
    return addressX >= SQUARE_LEFT && addressX < SQUARE_LEFT + SQUARE_SIZE &&
        addressY >= 0 && addressY < SQUARE_SIZE;
}

bool Tektronix4014ScopeMapping::clipSegment(double segmentRef[4], double minimumX,
    double minimumY, double maximumX, double maximumY)
{
    for ( int i = 0; i < 4; i++ ) {
        if ( !(std::fabs(segmentRef[i]) <= java::Double::MAX_VALUE) ) {
            return false;
        }
    }

    const double x0 = segmentRef[0];
    const double y0 = segmentRef[1];
    const double dx = segmentRef[2] - x0;
    const double dy = segmentRef[3] - y0;
    // For each side: the advance to the outside, and the distance to it
    const double advance[4] = { -dx, dx, -dy, dy };
    const double distance[4] = { x0 - minimumX, maximumX - x0, y0 - minimumY, maximumY - y0 };
    double first = 0.0;
    double last = 1.0;

    for ( int i = 0; i < 4; i++ ) {
        if ( advance[i] < 0.0 ) {
            first = java::Math::max(first, distance[i] / advance[i]);
        }
        else if ( advance[i] > 0.0 ) {
            last = java::Math::min(last, distance[i] / advance[i]);
        }
        else if ( distance[i] < 0.0 ) {
            return false;
        }
    }
    if ( first > last ) {
        return false;
    }
    // The limits hide the rounding errors of the intersections
    if ( last < 1.0 ) {
        segmentRef[2] = java::Math::max(minimumX, java::Math::min(maximumX, x0 + last * dx));
        segmentRef[3] = java::Math::max(minimumY, java::Math::min(maximumY, y0 + last * dy));
    }
    if ( first > 0.0 ) {
        segmentRef[0] = java::Math::max(minimumX, java::Math::min(maximumX, x0 + first * dx));
        segmentRef[1] = java::Math::max(minimumY, java::Math::min(maximumY, y0 + first * dy));
    }
    return true;
}

bool Tektronix4014ScopeMapping::clipToSquare(double segmentRef[4])
{
    return clipSegment(segmentRef, -1.0, -1.0, 1.0, 1.0);
}

bool Tektronix4014ScopeMapping::clipToPage(double segmentRef[4])
{
    return clipSegment(segmentRef, 0.0, 0.0, PAGE_WIDTH - 1, PAGE_HEIGHT - 1);
}
