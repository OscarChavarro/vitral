#ifndef __AUTO_STEREOGRAM_GENERATOR__
#define __AUTO_STEREOGRAM_GENERATOR__

#include "vsdk/toolkit/render/RenderingElement.h"
class RGBImageUncompressed;
class ZBuffer;

class AutoStereogramGenerator : public RenderingElement {
public:
    /// BORROW: `resultRef`, `tilePatternRef`, `depthMapRef`: valid during the call; never deleted
    /// here.
    static void generate(RGBImageUncompressed* resultRef, RGBImageUncompressed* tilePatternRef, ZBuffer* depthMapRef);
};

#endif
