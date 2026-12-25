#ifndef __CAMERA_VOLUME_PAINTER__
#define __CAMERA_VOLUME_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class Camera;
class GizmoPrimitiveSink;

/**
Presentation of the viewing volume of a `Camera`, shared by every adapter
that draws it, as segments in the space of the camera (its origin at the
position of the camera, looking along +x), to be transformed by its rotation
and position:

- The origin: three short segments along the axes, `ORIGIN_LINE_WIDTH`
  pixels wide, in `ORIGIN_COLOR`.
- The volume, `FRUSTUM_LINE_WIDTH` pixels wide, in `FRUSTUM_COLOR`: the
  frames of the near and far planes, each with a cross at its center and an
  arrow pointing up, and the four edges that join them.

C++ counterpart of Java's `vsdk.toolkit.render.CameraVolumePainter`.
*/
class CameraVolumePainter {
public:
    static const ColorRgb ORIGIN_COLOR;
    static const ColorRgb FRUSTUM_COLOR;
    static const double ORIGIN_LINE_WIDTH;
    static const double FRUSTUM_LINE_WIDTH;
    /// Length of the segments of the origin
    static const double ORIGIN_SIZE;

    /**
    Adds the segments of the origin and then the ones of the volume.
    @param outRef sink receiving the segments
    @param camRef the camera
    */
    /// BORROW: `outRef`, `camRef`: valid during the call; never deleted here.
    static void paint(GizmoPrimitiveSink* outRef, const Camera* camRef);

private:
    CameraVolumePainter();

    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void addPlane(GizmoPrimitiveSink* outRef, double x, double w,
                         double h);
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void addLine(GizmoPrimitiveSink* outRef, double x1, double y1,
                        double z1, double x2, double y2, double z2,
                        const ColorRgb& color, double lineWidth);
};

#endif
