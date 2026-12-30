#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/viewport/ViewportDecorationPainter.h"

// Definitions of the constants (needed by C++11 when they are odr-used)
const int ViewportDecorationPainter::BASE_TITLE_FONT_SIZE;
const int ViewportDecorationPainter::BASE_TITLE_BORDER_X;
const int ViewportDecorationPainter::BASE_TITLE_BORDER_Y;
const int ViewportDecorationPainter::GRID_CELLS;
constexpr double ViewportDecorationPainter::GRID_CELL_SIZE;
const ColorRgb ViewportDecorationPainter::GRID_COLOR(0.37, 0.37, 0.37);
const ColorRgb ViewportDecorationPainter::GRID_AXES_COLOR(0, 0, 0);
const ColorRgb ViewportDecorationPainter::SELECTED_BORDER_COLOR(1.0, 0.96, 0.0);
const ColorRgb ViewportDecorationPainter::BORDER_COLOR(0.21, 0.25, 0.29);
const ColorRgb ViewportDecorationPainter::BORDER_INTERIOR_COLOR(0, 0, 0);

ViewportDecorationPainter::ViewportDecorationPainter()
{
}

static java::ArrayList<Vector3Dd> rectangle(double x1, double y1, double x2,
                                            double y2)
{
    java::ArrayList<Vector3Dd> r;

    r.add(Vector3Dd(x1, y1, 0));
    r.add(Vector3Dd(x2, y1, 0));
    r.add(Vector3Dd(x2, y2, 0));
    r.add(Vector3Dd(x1, y2, 0));
    return r;
}

void ViewportDecorationPainter::paintBorder(GizmoPrimitiveSink* outRef,
    ViewportSet* viewportSetRef, const Viewport* viewportRef)
{
    if ( outRef == nullptr || viewportSetRef == nullptr || viewportRef == nullptr ||
         !viewportRef->isActive() || viewportRef->getBorder() <= 0 ) {
        return;
    }
    double epsilonx = 2.0 / ((double)viewportSetRef->getSizeXInPixels());
    double epsilony = 2.0 / ((double)viewportSetRef->getSizeYInPixels());
    double dx = viewportRef->getBorder() * epsilonx;
    double dy = viewportRef->getBorder() * epsilony;
    double x1 = viewportRef->getStartXPercent()*2 - 1;
    double y1 = viewportRef->getStartYPercent()*2 - 1;
    double x2 = x1 + viewportRef->getSizeXPercent()*2;
    double y2 = y1 + viewportRef->getSizeYPercent()*2;
    const ColorRgb& outer = viewportSetRef->isSelected(viewportRef) ?
        SELECTED_BORDER_COLOR : BORDER_COLOR;

    outRef->addPolygon(rectangle(x1, y1, x2, y2), outer, 1.0);
    outRef->addPolygon(rectangle(x1 + 2*dx, y1 + 2*dy, x2 - 2*dx, y2 - 2*dy),
        BORDER_INTERIOR_COLOR, 1.0);
}

Matrix4x4d ViewportDecorationPainter::calculateGridTransform(
    const Camera* cameraRef)
{
    Matrix4x4d r = cameraRef->getRotation();
    double yaw = java::Math::toDegrees(r.obtainEulerYawAngle());
    double pitch = java::Math::toDegrees(r.obtainEulerPitchAngle());

    if ( cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL &&
         (pitch > -45 && pitch < 45) ) {
        if ( (yaw > 45 && yaw < 135) || (yaw < -45 && yaw > -135) ) {
            return Matrix4x4d().axisRotation(java::Math::toRadians(90), 1, 0, 0);
        }
        return Matrix4x4d().axisRotation(java::Math::toRadians(90), 0, 1, 0);
    }
    return Matrix4x4d();
}

/// BORROW: `outRef`: valid during the call; never deleted here.
static void addGridLine(GizmoPrimitiveSink* outRef, const Matrix4x4d& m,
                        double x0, double y0, double x1, double y1,
                        const ColorRgb& color)
{
    outRef->addSegment(m.multiply(Vector3Dd(x0, y0, 0)),
        m.multiply(Vector3Dd(x1, y1, 0)), color, 1.0, 0.0);
}

void ViewportDecorationPainter::paintGrid(GizmoPrimitiveSink* outRef,
                                          const Camera* cameraRef)
{
    if ( outRef == nullptr || cameraRef == nullptr ) {
        return;
    }
    Matrix4x4d m = calculateGridTransform(cameraRef);
    int nx = GRID_CELLS;
    int ny = GRID_CELLS;
    double dx = GRID_CELL_SIZE;
    double dy = GRID_CELL_SIZE;
    double minx = -(((double)nx)/2) * dx;
    double maxx = (((double)nx)/2) * dx;
    double miny = -(((double)ny)/2) * dy;
    double maxy = (((double)ny)/2) * dy;
    int x;
    int y;

    for ( x = 0; x <= nx; x++ ) {
        if ( x == nx/2 ) continue;
        addGridLine(outRef, m, minx + ((double)x)*dx, miny,
            minx + ((double)x)*dx, maxy, GRID_COLOR);
    }
    for ( y = 0; y <= ny; y++ ) {
        if ( y == ny/2 ) continue;
        addGridLine(outRef, m, minx, minx + ((double)y)*dy, maxx,
            minx + ((double)y)*dy, GRID_COLOR);
    }
    addGridLine(outRef, m, minx + ((double)(nx/2))*dx, miny,
        minx + ((double)(nx/2))*dx, maxy, GRID_AXES_COLOR);
    addGridLine(outRef, m, minx, minx + ((double)(ny/2))*dy, maxx,
        minx + ((double)(ny/2))*dy, GRID_AXES_COLOR);
}

void ViewportDecorationPainter::paintTitle(Gizmo2DDrawList* outRef,
    ViewportSet* viewportSetRef, Viewport* viewportRef,
    const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    if ( outRef == nullptr || viewportSetRef == nullptr || viewportRef == nullptr ||
         measurerRef == nullptr ) {
        return;
    }
    /// BORROW: result of `ViewportSet::getElementScaler`; valid in this function; never deleted
    /// here.
    ViewportElementScaler* elementScalerRef = viewportSetRef->getElementScaler();
    java::String title = viewportSetRef->getTitleFor(viewportRef);
    int fontSize = elementScalerRef->scaleSize(BASE_TITLE_FONT_SIZE);
    int borderx = elementScalerRef->scaleSize(BASE_TITLE_BORDER_X);
    int bordery = elementScalerRef->scaleSize(BASE_TITLE_BORDER_Y);
    int width = measurerRef->getTextWidth(title, fontSize);
    int height = measurerRef->getTextHeight(fontSize);

    // The area of the title (its border included, so it can be easily
    // pointed) is informed to the model, for interaction
    viewportRef->setTitleArea(0, 0, width + 2*borderx, height + 2*bordery);
    outRef->addOverlayLabel(borderx, height + bordery, title,
        viewportSetRef->getTitleColorFor(viewportRef), fontSize,
        Gizmo2DDrawList::Alignment::LOWER_LEFT);
}
