#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomMapLinePainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

const double DoomMapLinePainter::WIDTH = 3.0;
const double DoomMapLinePainter::EMPHASIZED_WIDTH = 6.0;
const double DoomMapLinePainter::SELECTED_SIDE_WIDTH = 12.0;
const double DoomMapLinePainter::RING_SIDE_WIDTH = 1.5;
const double DoomMapLinePainter::MARK_LENGTH = 12.0;
const double DoomMapLinePainter::EMPHASIZED_MARK_LENGTH = 24.0;
const double DoomMapLinePainter::MARK_PROPORTION = 0.4;
const double DoomMapLinePainter::LABEL_GAP = 10.0;

void DoomMapLinePainter::paintFrames(Gizmo3DDrawList* outRef,
                                     const ArrayList<DoomMapLineFrame>& frames,
                                     const Camera& camera, BOOLEAN emphasized)
{
    long i;
    const CameraRaySampler view(camera);
    const double nearPlane = camera.getNearPlaneDistance();
    const double width = emphasized ? EMPHASIZED_WIDTH : WIDTH;
    ArrayList<Vector3Dd> triangles;

    for ( i = 0; i < frames.size(); i++ ) {
        addFrame(&triangles, frames.get(i), view, nearPlane, width);
    }
    outRef->addTriangles(triangles, ColorRgb(1.0, 1.0, 0.0), 1.0);
}

void DoomMapLinePainter::paintSides(
    Gizmo3DDrawList* outRef, const ArrayList<DoomMapLineSideFrame>& sides,
    const Camera& camera, double width, double markLength)
{
    long i;
    const CameraRaySampler view(camera);
    const double nearPlane = camera.getNearPlaneDistance();
    ArrayList<Vector3Dd> triangles;

    for ( i = 0; i < sides.size(); i++ ) {
        addFrame(&triangles, sides.get(i).getFrame(), view, nearPlane, width);
        addMarks(&triangles, sides.get(i).getFrame(), view, nearPlane, width,
            markLength);
    }
    outRef->addTriangles(triangles, ColorRgb(1.0, 1.0, 0.0), 1.0);
}

void DoomMapLinePainter::addFrame(ArrayList<Vector3Dd>* trianglesRef,
                                  const DoomMapLineFrame& frame,
                                  const CameraRaySampler& view,
                                  double nearPlane, double width)
{
    long i;
    const DoomMapVertexColumn& start = frame.getStart();
    const DoomMapVertexColumn& end = frame.getEnd();

    for ( i = 0; i < frame.getHeightCount(); i++ ) {
        addLine(trianglesRef, pointOf(start, start.getHeight(i)),
            pointOf(end, end.getHeight(i)), view, nearPlane, width);
    }
    addLine(trianglesRef, pointOf(start, start.getLowest()),
        pointOf(start, start.getHighest()), view, nearPlane, width);
    addLine(trianglesRef, pointOf(end, end.getLowest()),
        pointOf(end, end.getHighest()), view, nearPlane, width);
}

void DoomMapLinePainter::addMarks(ArrayList<Vector3Dd>* trianglesRef,
                                  const DoomMapLineFrame& frame,
                                  const CameraRaySampler& view,
                                  double nearPlane, double width,
                                  double markLength)
{
    long i;
    const BOOLEAN orthogonal =
        view.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL;

    for ( i = 0; i < frame.getHeightCount(); i++ ) {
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
            Math::max(1.0, view.getViewportYSize());
        if ( !orthogonal ) {
            pixel *= Math::max(nearPlane, depth);
        }
        const double length =
            Math::min(markLength * pixel, MARK_PROPORTION * edgeLength);
        const Vector3Dd right(along.y() / edgeLength, -along.x() / edgeLength,
            0.0);
        addLine(trianglesRef, middle, middle.add(right.multiply(length)), view,
            nearPlane, width);
    }
}

Vector3Dd DoomMapLinePainter::pointOf(const DoomMapVertexColumn& column,
                                      long height)
{
    return Vector3Dd(column.getPosition().x(), column.getPosition().y(),
        height);
}

void DoomMapLinePainter::addLine(ArrayList<Vector3Dd>* trianglesRef,
                                 const Vector3Dd& start, const Vector3Dd& end,
                                 const CameraRaySampler& view,
                                 double nearPlane, double width)
{
    const BOOLEAN orthogonal =
        view.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL;
    double startDepth =
        start.subtract(view.getEyePosition()).dotProduct(view.getFront());
    double endDepth =
        end.subtract(view.getEyePosition()).dotProduct(view.getFront());
    Vector3Dd from = start;
    Vector3Dd to = end;

    if ( !orthogonal ) {
        if ( startDepth < nearPlane && endDepth < nearPlane ) {
            return;
        }
        if ( startDepth < nearPlane ) {
            from = start.add(end.subtract(start).multiply(
                (nearPlane - startDepth) / (endDepth - startDepth)));
            startDepth = nearPlane;
        }
        else if ( endDepth < nearPlane ) {
            to = start.add(end.subtract(start).multiply(
                (nearPlane - startDepth) / (endDepth - startDepth)));
            endDepth = nearPlane;
        }
    }
    // The normal of the plane of the segment and the eye is across every point of the segment
    const Vector3Dd along = to.subtract(from);
    Vector3Dd towards = view.getFront();
    if ( !orthogonal ) {
        towards = from.subtract(view.getEyePosition());
    }
    const Vector3Dd normal = along.crossProduct(towards);
    if ( normal.length() <= 1.0e-9 * along.length() * towards.length() ) {
        return;
    }
    const double halfWidth = width / 2.0 * view.getViewPlaneHeight() /
        Math::max(1.0, view.getViewportYSize());
    const Vector3Dd across = normal.normalized().multiply(halfWidth);
    const Vector3Dd fromAcross = across.multiply(orthogonal ? 1.0 : startDepth);
    const Vector3Dd toAcross = across.multiply(orthogonal ? 1.0 : endDepth);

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
    const BOOLEAN startSeen =
        cameraRef->projectPoint(pointOf(start, start.getHighest()), &startPixel);
    const BOOLEAN endSeen =
        cameraRef->projectPoint(pointOf(end, end.getHighest()), &endPixel);
    Vector3Dd outwards(0.0, 0.0, 0.0);

    if ( startSeen && endSeen &&
         endPixel.subtract(startPixel).length() > 0.0 ) {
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
    Gizmo2DDrawList* outRef, long vertex, const Vector3Dd& pixel,
    const Vector3Dd& outwards,
    const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const String text = String::valueOf(vertex);
    Vector3Dd direction(0.0, -1.0, 0.0);

    if ( outwards.length() > 0.0 ) {
        direction = outwards;
    }
    const double distance = LABEL_GAP +
        Math::abs(direction.x()) * measurerRef->getTextWidth(text, FONT_SIZE) / 2.0 +
        Math::abs(direction.y()) * measurerRef->getTextHeight(FONT_SIZE) / 2.0;
    outRef->addOverlayLabel(pixel.x() + distance * direction.x(),
        pixel.y() + distance * direction.y(), text, ColorRgb(1.0, 1.0, 0.0),
        FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
}
