#ifndef __SKETCHPAD_WINDOW__
#define __SKETCHPAD_WINDOW__

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadUnits.h"

/**
The part of the page that the scope shows. It moves and changes its scale,
but does not turn.
*/
class SketchpadWindow {
  private:
    double centerX;
    double centerY;
    double halfSize;

  public:
    SketchpadWindow() : centerX(0.0), centerY(0.0), halfSize(SketchpadUnits::DEFAULT_SCOPE_HALF_SIZE) {}
    SketchpadWindow(double inCenterX, double inCenterY, double inHalfSize)
        : centerX(inCenterX), centerY(inCenterY), halfSize(inHalfSize)
    {
    }

    double getCenterX() const { return centerX; }
    double getCenterY() const { return centerY; }
    void setCenter(double x, double y) { centerX = x; centerY = y; }
    /** @return page units from the center of the scope to its side */
    double getHalfSize() const { return halfSize; }
    void setHalfSize(double value)
    {
        halfSize = value < MINIMUM_HALF_SIZE ? MINIMUM_HALF_SIZE :
            (value > MAXIMUM_HALF_SIZE ? MAXIMUM_HALF_SIZE : value);
    }

    double toScopeX(double pageX) const { return (pageX - centerX) / halfSize; }
    double toScopeY(double pageY) const { return (pageY - centerY) / halfSize; }
    double toPageX(double scopeX) const { return centerX + scopeX * halfSize; }
    double toPageY(double scopeY) const { return centerY + scopeY * halfSize; }

    static constexpr double MINIMUM_HALF_SIZE = 1e-3;
    static constexpr double MAXIMUM_HALF_SIZE = 1e4;
};

#endif
