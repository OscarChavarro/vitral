#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomMapVertexPainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

const double DoomMapVertexPainter::BOX_SIZE = 8.0;
const double DoomMapVertexPainter::MINIMUM_BOX_PIXELS = 10.0;
const double DoomMapVertexPainter::POINT_SIZE = 4.0;
const double DoomMapVertexPainter::EMPHASIZED_POINT_SIZE = 9.0;
const double DoomMapVertexPainter::LINE_WIDTH = 1.0;
const double DoomMapVertexPainter::EMPHASIZED_LINE_WIDTH = 2.0;
const double DoomMapVertexPainter::LABEL_GAP = 3.0;
const double DoomMapVertexPainter::NOTE_GAP = 8.0;
const double DoomMapVertexPainter::POINT_DEPTH_BIAS = -2.0e-4;
const double DoomMapVertexPainter::LINE_DEPTH_BIAS = -1.0e-4;

double DoomMapVertexPainter::getBoxSize(const Camera& camera)
{
    if ( camera.getProjectionMode() != Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return BOX_SIZE;
    }
    const double unitsPerPixel = 2.0 / (camera.getOrthogonalZoom() *
        Math::max(1.0, camera.getViewportYSize()));
    return Math::max(BOX_SIZE, MINIMUM_BOX_PIXELS * unitsPerPixel);
}

void DoomMapVertexPainter::paintBox(Gizmo3DDrawList* outRef,
                                    const DoomMapVertexColumn& column,
                                    double boxSize, BOOLEAN emphasized)
{
    long i;
    const ColorRgb white(1.0, 1.0, 1.0);
    const double half = boxSize / 2.0;
    const double x = column.getPosition().x();
    const double y = column.getPosition().y();
    const double width = emphasized ? EMPHASIZED_LINE_WIDTH : LINE_WIDTH;
    double cornerX[4];
    double cornerY[4];

    cornerX[0] = cornerX[3] = x - half;
    cornerX[1] = cornerX[2] = x + half;
    cornerY[0] = cornerY[1] = y - half;
    cornerY[2] = cornerY[3] = y + half;
    for ( i = 0; i < 4; i++ ) {
        const long next = (i + 1) % 4;
        const Vector3Dd low(cornerX[i], cornerY[i], column.getLowest());
        const Vector3Dd high(cornerX[i], cornerY[i], column.getHighest());
        outRef->addSegment(low, Vector3Dd(cornerX[next], cornerY[next],
            column.getLowest()), white, width, LINE_DEPTH_BIAS);
        outRef->addSegment(high, Vector3Dd(cornerX[next], cornerY[next],
            column.getHighest()), white, width, LINE_DEPTH_BIAS);
        outRef->addSegment(low, high, white, width, LINE_DEPTH_BIAS);
    }
}

void DoomMapVertexPainter::paintPoints(Gizmo3DDrawList* outRef,
                                       const DoomMapVertexColumn& column,
                                       BOOLEAN emphasized)
{
    long i;
    const ColorRgb red(1.0, 0.0, 0.0);

    for ( i = 0; i < column.getHeightCount(); i++ ) {
        outRef->addPoint(Vector3Dd(column.getPosition().x(),
            column.getPosition().y(), column.getHeight(i)), red,
            emphasized ? EMPHASIZED_POINT_SIZE : POINT_SIZE,
            POINT_DEPTH_BIAS);
    }
}

void DoomMapVertexPainter::paintLabel(Gizmo2DDrawList* outRef,
                                      const DoomMapVertexColumn& column,
                                      Camera* cameraRef, double boxSize,
                                      BOOLEAN emphasized)
{
    const Vector3Dd top(column.getPosition().x(), column.getPosition().y(),
        column.getHighest());
    Vector3Dd pixel;

    if ( !cameraRef->projectPoint(top, &pixel) ) {
        return;
    }
    double gap = LABEL_GAP;
    if ( cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        gap += boxSize / 2.0 * cameraRef->getOrthogonalZoom() *
            cameraRef->getViewportYSize() / 2.0;
    }
    const String text = String::valueOf(column.getIndex());
    int fontSize = FONT_SIZE;

    if ( emphasized ) {
        fontSize = EMPHASIZED_FONT_SIZE;
    }
    outRef->addOverlayLabel(pixel.x() + gap, pixel.y(), text,
        ColorRgb(1.0, 1.0, 1.0), fontSize,
        Gizmo2DDrawList::Alignment::LOWER_LEFT);
}

void DoomMapVertexPainter::paintNote(
    Gizmo2DDrawList* outRef, const Vector3Dd& position, const String& text,
    Camera* cameraRef, const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    Vector3Dd pixel;

    if ( !cameraRef->projectPoint(position, &pixel) ) {
        return;
    }
    const double half =
        measurerRef->getTextWidth(text, NOTE_FONT_SIZE) / 2.0 + NOTE_GAP;
    const double x = Math::max(half,
        Math::min(cameraRef->getViewportXSize() - half, pixel.x()));
    const double distance =
        NOTE_GAP + measurerRef->getTextHeight(NOTE_FONT_SIZE) / 2.0;
    const double y = pixel.y() < 2.0 * distance ?
        pixel.y() + distance : pixel.y() - distance;
    outRef->addOverlayLabel(x, y, text, ColorRgb(1.0, 1.0, 1.0), NOTE_FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}
