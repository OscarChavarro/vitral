#ifndef __POLYGON_SCAN_CONVERTER__
#define __POLYGON_SCAN_CONVERTER__

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ScreenPolygon.h"
#include "vsdk/toolkit/render/raster/polygonScanConverter/RasterRectangle2D.h"

using RasterDepthValue = unsigned long;

/**
Point-sampled scan conversion of convex polygons after [HECK1990], writing one
payload per covered sample, with or without a depth test. It keeps no state. The template
implementations are in PolygonScanFlat.txx and PolygonScanZ.txx.
*/
class PolygonScanConverter final {
  private:
    static void incrementalizeYFlat(const PolygonVertex &p1, const PolygonVertex &p2, int y, double &sx, double &dsx);
    /// BORROW: `samplesRef`, `winRef`: valid during the call; never deleted here.
    template<class Sample>
    static void scanlineFlat(Sample *samplesRef, int stride, Sample value,
                             int y, double lSx, double rSx, const RasterRectangle2D *winRef);

    static RasterDepthValue depthValue(double depth);
    static void incrementalizeYZ(const PolygonVertex &p1, const PolygonVertex &p2, int y,
                                 double &sx, double &dsx, double &sz, double &dsz);
    /// BORROW: `samplesRef`, `depthRef`, `winRef`: valid during the call; never deleted here.
    template<class Sample>
    static void scanlineZ(Sample *samplesRef, RasterDepthValue *depthRef, int stride, Sample value,
                          int y, double lSx, double lSz, double rSx, double rSz, const RasterRectangle2D *winRef);

  public:
    static constexpr RasterDepthValue MAXIMUM_DEPTH = 4294967295UL;

    PolygonScanConverter() = delete;

    /// BORROW: `samplesRef`: array of the visibility buffer of the caller; written during the call.
    /// BORROW: `pRef`: valid during the call; never deleted here.
    /// BORROW: `winRef`: window of the caller; read during the call.
    template<class Sample>
    static void scanFlat(Sample *samplesRef, int stride, Sample value, const ScreenPolygon *pRef, const RasterRectangle2D *winRef);

    /// BORROW: `samplesRef`: array of the visibility buffer of the caller; written during the call.
    /// BORROW: `depthRef`: depth array of the raster context of the caller; written during the
    /// call.
    /// BORROW: `pRef`: valid during the call; never deleted here.
    /// BORROW: `windowRef`: window of the caller; read during the call.
    template<class Sample>
    static void scanZ(Sample *samplesRef, RasterDepthValue *depthRef, int stride, Sample value,
                      const ScreenPolygon *pRef, const RasterRectangle2D *windowRef);
};

#endif
