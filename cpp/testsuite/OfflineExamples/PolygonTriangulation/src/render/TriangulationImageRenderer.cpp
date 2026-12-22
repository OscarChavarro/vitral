#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "model/PolygonModel.h"
#include "model/RenderTransform.h"
#include "render/ConstraintRasterizer.h"
#include "render/PolygonRasterizer.h"
#include "render/TriangleRasterizer.h"
#include "render/TriangulationImageRenderer.h"

void
TriangulationImageRenderer::render(const PolygonModel& model, const PolygonTriangulation& triangulation,
    RGBImageUncompressed& image)
{
    const RGBPixel borderColor(static_cast<char>(255), static_cast<char>(255), 0);
    const RGBPixel constraintColor(0, 0, 0);
    const RenderTransform leftZone = RenderTransform::compute(model.getPolygon2D(), model);
    const RenderTransform rightZone = leftZone.movedRight(model.getZoneWidth());

    image.init(model.getImageWidth(), model.getImageHeight());
    image.createTestPattern();
    PolygonRasterizer::renderSmoothFilledPolygon(image, model.getPolygon2D(), leftZone, borderColor);
    TriangleRasterizer::renderTriangulatedPolygon(image, model.getPolygon2D(), triangulation,
        rightZone, borderColor);
    ConstraintRasterizer::renderConstraints(image, model.getConstraints(), leftZone, constraintColor);
    ConstraintRasterizer::renderConstrainedEdges(image, model.getConstraints(), triangulation, rightZone,
        constraintColor);
}
