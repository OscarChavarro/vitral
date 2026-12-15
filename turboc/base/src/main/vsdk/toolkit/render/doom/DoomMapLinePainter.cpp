#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomMapLinePainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

const double DoomMapLinePainter::WIDTH = 3.0;
const double DoomMapLinePainter::EMPHASIZED_WIDTH = 6.0;
const double DoomMapLinePainter::LABEL_GAP = 10.0;

void DoomMapLinePainter::paintFrames(Gizmo3DDrawList* out,
                                     const ArrayList<DoomMapLineFrame>& frames,
                                     const Camera& camera, BOOLEAN emphasized)
{
    long i;
    long j;
    const CameraRaySampler view(camera);
    const double nearPlane = camera.getNearPlaneDistance();
    const double width = emphasized ? EMPHASIZED_WIDTH : WIDTH;
    ArrayList<Vector3Dd> triangles;

    for ( i = 0; i < frames.size(); i++ ) {
        const DoomMapVertexColumn& start = frames.get(i).getStart();
        const DoomMapVertexColumn& end = frames.get(i).getEnd();
        for ( j = 0; j < frames.get(i).getHeightCount(); j++ ) {
            addLine(&triangles, pointOf(start, start.getHeight(j)),
                pointOf(end, end.getHeight(j)), view, nearPlane, width);
        }
        addLine(&triangles, pointOf(start, start.getLowest()),
            pointOf(start, start.getHighest()), view, nearPlane, width);
        addLine(&triangles, pointOf(end, end.getLowest()),
            pointOf(end, end.getHighest()), view, nearPlane, width);
    }
    out->addTriangles(triangles, ColorRgb(1.0, 1.0, 0.0), 1.0);
}

Vector3Dd DoomMapLinePainter::pointOf(const DoomMapVertexColumn& column,
                                      long height)
{
    return Vector3Dd(column.getPosition().x(), column.getPosition().y(),
        height);
}

void DoomMapLinePainter::addLine(ArrayList<Vector3Dd>* triangles,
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
    const BOOLEAN startSeen =
        camera->projectPoint(pointOf(start, start.getHighest()), &startPixel);
    const BOOLEAN endSeen =
        camera->projectPoint(pointOf(end, end.getHighest()), &endPixel);
    Vector3Dd outwards(0.0, 0.0, 0.0);

    if ( startSeen && endSeen &&
         endPixel.subtract(startPixel).length() > 0.0 ) {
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
    Gizmo2DDrawList* out, long vertex, const Vector3Dd& pixel,
    const Vector3Dd& outwards,
    const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const String text = String::valueOf(vertex);
    Vector3Dd direction(0.0, -1.0, 0.0);

    if ( outwards.length() > 0.0 ) {
        direction = outwards;
    }
    const double distance = LABEL_GAP +
        Math::abs(direction.x()) * measurer->getTextWidth(text, FONT_SIZE) / 2.0 +
        Math::abs(direction.y()) * measurer->getTextHeight(FONT_SIZE) / 2.0;
    out->addOverlayLabel(pixel.x() + distance * direction.x(),
        pixel.y() + distance * direction.y(), text, ColorRgb(1.0, 1.0, 0.0),
        FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
}
