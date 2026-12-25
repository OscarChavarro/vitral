#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/SelectionCorners.h"

const double SelectionCorners::DEFAULT_BORDER_FRACTION = 0.01;
const double SelectionCorners::DEFAULT_LINE_FRACTION = 0.25;

ColorRgb SelectionCorners::getDefaultColor()
{
    return ColorRgb(1, 1, 1);
}

ArrayList<Vector3Dd> SelectionCorners::buildSegments(const double* minmaxRef)
{
    return buildSegments(minmaxRef, DEFAULT_BORDER_FRACTION,
                         DEFAULT_LINE_FRACTION);
}

ArrayList<Vector3Dd> SelectionCorners::buildSegments(
    const double* minmaxRef, double borderFraction, double lineFraction)
{
    ArrayList<Vector3Dd> segments;
    if ( minmaxRef == NULL ) {
        return segments;
    }

    Vector3Dd minCorner(minmaxRef[0], minmaxRef[1], minmaxRef[2]);
    Vector3Dd maxCorner(minmaxRef[3], minmaxRef[4], minmaxRef[5]);
    Vector3Dd size = maxCorner.subtract(minCorner);

    minCorner = minCorner.subtract(size.multiply(borderFraction));
    maxCorner = maxCorner.add(size.multiply(borderFraction));

    Vector3Dd line = size.multiply(lineFraction);

    int corner;

    for ( corner = 0; corner < NUMBER_OF_CORNERS; corner++ ) {
        BOOLEAN atMaxX = (corner & 1) != 0;
        BOOLEAN atMaxY = (corner & 2) != 0;
        BOOLEAN atMaxZ = (corner & 4) != 0;
        Vector3Dd origin(
            atMaxX ? maxCorner.x() : minCorner.x(),
            atMaxY ? maxCorner.y() : minCorner.y(),
            atMaxZ ? maxCorner.z() : minCorner.z());
        double sx = atMaxX ? -line.x() : line.x();
        double sy = atMaxY ? -line.y() : line.y();
        double sz = atMaxZ ? -line.z() : line.z();

        segments.add(origin);
        segments.add(origin.add(Vector3Dd(sx, 0, 0)));
        segments.add(origin);
        segments.add(origin.add(Vector3Dd(0, sy, 0)));
        segments.add(origin);
        segments.add(origin.add(Vector3Dd(0, 0, sz)));
    }
    return segments;
}
