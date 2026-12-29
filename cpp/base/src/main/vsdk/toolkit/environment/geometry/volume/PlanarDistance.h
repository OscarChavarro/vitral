#ifndef __PLANAR_DISTANCE__
#define __PLANAR_DISTANCE__

#include "java/lang/Math.h"

/**
Distances on a plane, for the solids that are the extrusion or the revolution
of a planar figure
*/
class PlanarDistance {
  public:
    /** @return distance from (x, y) to the segment from (ax, ay) to (bx, by) */
    static double toSegment(double x, double y, double ax, double ay, double bx, double by)
    {
        const double ex = bx - ax;
        const double ey = by - ay;
        const double squared = ex * ex + ey * ey;
        const double s = squared > 0 ? ((x - ax) * ex + (y - ay) * ey) / squared : 0;
        const double k = java::Math::min(java::Math::max(s, 0.0), 1.0);
        const double dx = x - ax - k * ex;
        const double dy = y - ay - k * ey;
        return java::Math::sqrt(dx * dx + dy * dy);
    }

    /**
    @param planar signed distance to a figure on the plane z = 0
    @return signed distance to the figure swept from z = 0 to z = `height`
    */
    static double swept(double planar, double z, double height)
    {
        const double axial = java::Math::abs(z - 0.5 * height) - 0.5 * height;
        if ( planar > 0 && axial > 0 ) {
            return java::Math::sqrt(planar * planar + axial * axial);
        }
        return java::Math::max(planar, axial);
    }

  private:
    PlanarDistance() {}
};

#endif
