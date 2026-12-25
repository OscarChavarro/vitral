#include "vsdk/toolkit/render/doom/DoomMapLinePainter.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

constexpr double DoomMapLinePainter::WIDTH;
constexpr double DoomMapLinePainter::EMPHASIZED_WIDTH;
constexpr double DoomMapLinePainter::SELECTED_SIDE_WIDTH;
constexpr double DoomMapLinePainter::RING_SIDE_WIDTH;
constexpr double DoomMapLinePainter::MARK_LENGTH;
constexpr double DoomMapLinePainter::EMPHASIZED_MARK_LENGTH;
constexpr double DoomMapLinePainter::MARK_PROPORTION;
constexpr int DoomMapLinePainter::FONT_SIZE;
constexpr double DoomMapLinePainter::LABEL_GAP;

void DoomMapLinePainter::paintFrames(
    Gizmo3DDrawList* outRef, const java::ArrayList<DoomMapLineFrame>& frames,
    const Camera* cameraRef, bool emphasized)
{
    const CameraRaySampler view(*cameraRef);
    const double near = cameraRef->getNearPlaneDistance();
    const double width = emphasized ? EMPHASIZED_WIDTH : WIDTH;
    java::ArrayList<Vector3Dd> triangles;

    for ( int i = 0; i < frames.size(); i++ ) {
        addFrame(&triangles, frames.get(i), view, near, width);
    }
    outRef->addTriangles(triangles, ColorRgb(1.0, 1.0, 0.0), 1.0);
}

void DoomMapLinePainter::paintSides(
    Gizmo3DDrawList* outRef, const java::ArrayList<DoomMapLineSideFrame>& sides,
    const Camera* cameraRef, double width, double markLength)
{
    const CameraRaySampler view(*cameraRef);
    const double near = cameraRef->getNearPlaneDistance();
    java::ArrayList<Vector3Dd> triangles;

    for ( int i = 0; i < sides.size(); i++ ) {
        addFrame(&triangles, sides.get(i).getFrame(), view, near, width);
        addMarks(&triangles, sides.get(i).getFrame(), view, near, width,
            markLength);
    }
    outRef->addTriangles(triangles, ColorRgb(1.0, 1.0, 0.0), 1.0);
}

void DoomMapLinePainter::addFrame(java::ArrayList<Vector3Dd>* trianglesRef,
                                  const DoomMapLineFrame& frame,
                                  const CameraRaySampler& view, double near,
                                  double width)
{
    const DoomMapVertexColumn& start = frame.getStart();
    const DoomMapVertexColumn& end = frame.getEnd();
    for ( int i = 0; i < frame.getHeightCount(); i++ ) {
        addLine(trianglesRef, pointOf(start, start.getHeight(i)),
            pointOf(end, end.getHeight(i)), view, near, width);
    }
    addLine(trianglesRef, pointOf(start, start.getLowest()),
        pointOf(start, start.getHighest()), view, near, width);
    addLine(trianglesRef, pointOf(end, end.getLowest()),
        pointOf(end, end.getHighest()), view, near, width);
}

void DoomMapLinePainter::addMarks(java::ArrayList<Vector3Dd>* trianglesRef,
                                  const DoomMapLineFrame& frame,
                                  const CameraRaySampler& view, double near,
                                  double width, double markLength)
{
    const bool orthogonal =
        view.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL;
    for ( int i = 0; i < frame.getHeightCount(); i++ ) {
        const Vector3Dd start = pointOf(frame.getStart(), frame.getHeight(i));
        const Vector3Dd along =
            pointOf(frame.getEnd(), frame.getHeight(i)).subtract(start);
        const double edgeLength = along.length();
        if ( edgeLength <= 0.0 ) {
            continue;
        }
        const Vector3Dd middle = start.add(along.multiply(0.5));
        const double depth =
            middle.subtract(view.getEyePosition()).dotProduct(view.getFront());
        double pixel = view.getViewPlaneHeight() /
            java::Math::max(1.0, view.getViewportYSize());
        if ( !orthogonal ) {
            pixel *= java::Math::max(near, depth);
        }
        const double length = java::Math::min(markLength * pixel,
            MARK_PROPORTION * edgeLength);
        const Vector3Dd right(along.y() / edgeLength, -along.x() / edgeLength,
            0.0);
        addLine(trianglesRef, middle, middle.add(right.multiply(length)), view,
            near, width);
    }
}

Vector3Dd DoomMapLinePainter::pointOf(const DoomMapVertexColumn& column,
                                      int height)
{
    return Vector3Dd(column.getPosition().x(), column.getPosition().y(),
        height);
}

void DoomMapLinePainter::addLine(java::ArrayList<Vector3Dd>* trianglesRef,
                                 const Vector3Dd& start, const Vector3Dd& end,
                                 const CameraRaySampler& view, double near,
                                 double width)
{
    const bool orthogonal =
        view.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL;
    double startDepth =
        start.subtract(view.getEyePosition()).dotProduct(view.getFront());
    double endDepth =
        end.subtract(view.getEyePosition()).dotProduct(view.getFront());
    Vector3Dd from = start;
    Vector3Dd to = end;

    if ( !orthogonal ) {
        if ( startDepth < near && endDepth < near ) {
            return;
        }
        if ( startDepth < near ) {
            from = start.add(end.subtract(start).multiply(
                (near - startDepth) / (endDepth - startDepth)));
            startDepth = near;
        }
        else if ( endDepth < near ) {
            to = start.add(end.subtract(start).multiply(
                (near - startDepth) / (endDepth - startDepth)));
            endDepth = near;
        }
    }
    // The normal of the plane of the segment and the eye is across every point of the segment
    const Vector3Dd along = to.subtract(from);
    const Vector3Dd towards =
        orthogonal ? view.getFront() : from.subtract(view.getEyePosition());
    const Vector3Dd normal = along.crossProduct(towards);
    if ( normal.length() <= 1.0e-9 * along.length() * towards.length() ) {
        return;
    }
    const double halfWidth = width / 2.0 * view.getViewPlaneHeight() /
        java::Math::max(1.0, view.getViewportYSize());
    const Vector3Dd across = normal.normalized().multiply(halfWidth);
    const Vector3Dd fromAcross =
        orthogonal ? across : across.multiply(startDepth);
    const Vector3Dd toAcross = orthogonal ? across : across.multiply(endDepth);

    trianglesRef->add(from.subtract(fromAcross));
    trianglesRef->add(to.subtract(toAcross));
    trianglesRef->add(to.add(toAcross));
    trianglesRef->add(from.subtract(fromAcross));
    trianglesRef->add(to.add(toAcross));
    trianglesRef->add(from.add(fromAcross));
}

void DoomMapLinePainter::paintLabels(
    Gizmo2DDrawList* outRef, const DoomMapLineFrame& frame, Camera* cameraRef,
    const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const DoomMapVertexColumn& start = frame.getStart();
    const DoomMapVertexColumn& end = frame.getEnd();
    Vector3Dd startPixel;
    Vector3Dd endPixel;
    const bool startSeen =
        cameraRef->projectPoint(pointOf(start, start.getHighest()), &startPixel);
    const bool endSeen =
        cameraRef->projectPoint(pointOf(end, end.getHighest()), &endPixel);
    Vector3Dd outwards(0.0, 0.0, 0.0);

    if ( startSeen && endSeen && endPixel.subtract(startPixel).length() > 0.0 ) {
        outwards = endPixel.subtract(startPixel).normalized();
    }
    if ( startSeen ) {
        addLabel(outRef, start.getIndex(), startPixel, outwards.multiply(-1.0),
            measurerRef);
    }
    if ( endSeen ) {
        addLabel(outRef, end.getIndex(), endPixel, outwards, measurerRef);
    }
}

void DoomMapLinePainter::addLabel(
    Gizmo2DDrawList* outRef, int vertex, const Vector3Dd& pixel,
    const Vector3Dd& outwards, const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const java::String text = java::String::valueOf(vertex);
    const Vector3Dd direction =
        outwards.length() > 0.0 ? outwards : Vector3Dd(0.0, -1.0, 0.0);
    const double distance = LABEL_GAP +
        java::Math::abs(direction.x()) *
            measurerRef->getTextWidth(text, FONT_SIZE) / 2.0 +
        java::Math::abs(direction.y()) *
            measurerRef->getTextHeight(FONT_SIZE) / 2.0;
    outRef->addOverlayLabel(pixel.x() + distance * direction.x(),
        pixel.y() + distance * direction.y(), text, ColorRgb(1.0, 1.0, 0.0),
        FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
}
