#ifndef __BOX_POLYGON_CLIPPER__
#define __BOX_POLYGON_CLIPPER__

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ScreenPolygon.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/boxPolygonClipper/PolygonBox.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/boxPolygonClipper/PolygonClipOutcome.h"

/**
Clips a convex polygon to a screen space box with trivial acceptance and
rejection, after [HECK1990]. The plane by plane clipping is delegated to
ConvexWindowPolygonClipper. It keeps no state.
*/
class BoxPolygonClipper {
  private:
    // No instances (a deleted constructor in the cpp port)
    BoxPolygonClipper();

  public:
    static PolygonClipOutcome clipToBox(const ScreenPolygon &polygon, const PolygonBox &box);
};

#endif
