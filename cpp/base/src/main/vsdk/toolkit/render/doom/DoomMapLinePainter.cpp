#include "vsdk/toolkit/render/doom/DoomMapLinePainter.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

constexpr double DoomMapLinePainter::WIDTH;
constexpr double DoomMapLinePainter::EMPHASIZED_WIDTH;
constexpr int DoomMapLinePainter::FONT_SIZE;
constexpr double DoomMapLinePainter::LABEL_GAP;

void DoomMapLinePainter::paintFrames(
    Gizmo3DDrawList* out, const java::ArrayList<DoomMapLineFrame>& frames,
    const Camera* camera, bool emphasized)
{
    const CameraRaySampler view(*camera);
    const double near = camera->getNearPlaneDistance();
    const double width = emphasized ? EMPHASIZED_WIDTH : WIDTH;
    java::ArrayList<Vector3Dd> triangles;

    for ( int i = 0; i < frames.size(); i++ ) {
        const DoomMapVertexColumn& start = frames.get(i).getStart();
        const DoomMapVertexColumn& end = frames.get(i).getEnd();
        for ( int j = 0; j < frames.get(i).getHeightCount(); j++ ) {
            addLine(&triangles, pointOf(start, start.getHeight(j)),
                pointOf(end, end.getHeight(j)), view, near, width);
        }
        addLine(&triangles, pointOf(start, start.getLowest()),
            pointOf(start, start.getHighest()), view, near, width);
        addLine(&triangles, pointOf(end, end.getLowest()),
            pointOf(end, end.getHighest()), view, near, width);
    }
    out->addTriangles(triangles, ColorRgb(1.0, 1.0, 0.0), 1.0);
}

Vector3Dd DoomMapLinePainter::pointOf(const DoomMapVertexColumn& column,
                                      int height)
{
    return Vector3Dd(column.getPosition().x(), column.getPosition().y(),
        height);
}

void DoomMapLinePainter::addLine(java::ArrayList<Vector3Dd>* triangles,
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

    triangles->add(from.subtract(fromAcross));
    triangles->add(to.subtract(toAcross));
    triangles->add(to.add(toAcross));
    triangles->add(from.subtract(fromAcross));
    triangles->add(to.add(toAcross));
    triangles->add(from.add(fromAcross));
}

void DoomMapLinePainter::paintLabels(
    Gizmo2DDrawList* out, const DoomMapLineFrame& frame, Camera* camera,
    const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const DoomMapVertexColumn& start = frame.getStart();
    const DoomMapVertexColumn& end = frame.getEnd();
    Vector3Dd startPixel;
    Vector3Dd endPixel;
    const bool startSeen =
        camera->projectPoint(pointOf(start, start.getHighest()), &startPixel);
    const bool endSeen =
        camera->projectPoint(pointOf(end, end.getHighest()), &endPixel);
    Vector3Dd outwards(0.0, 0.0, 0.0);

    if ( startSeen && endSeen && endPixel.subtract(startPixel).length() > 0.0 ) {
        outwards = endPixel.subtract(startPixel).normalized();
    }
    if ( startSeen ) {
        addLabel(out, start.getIndex(), startPixel, outwards.multiply(-1.0),
            measurer);
    }
    if ( endSeen ) {
        addLabel(out, end.getIndex(), endPixel, outwards, measurer);
    }
}

void DoomMapLinePainter::addLabel(
    Gizmo2DDrawList* out, int vertex, const Vector3Dd& pixel,
    const Vector3Dd& outwards, const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const java::String text = java::String::valueOf(vertex);
    const Vector3Dd direction =
        outwards.length() > 0.0 ? outwards : Vector3Dd(0.0, -1.0, 0.0);
    const double distance = LABEL_GAP +
        java::Math::abs(direction.x()) *
            measurer->getTextWidth(text, FONT_SIZE) / 2.0 +
        java::Math::abs(direction.y()) *
            measurer->getTextHeight(FONT_SIZE) / 2.0;
    out->addOverlayLabel(pixel.x() + distance * direction.x(),
        pixel.y() + distance * direction.y(), text, ColorRgb(1.0, 1.0, 0.0),
        FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
}
