#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

const double DoomBspNodePainter::ORIGIN_SIZE = 14.0;
const double DoomBspNodePainter::ARROW_WIDTH = 4.0;
const double DoomBspNodePainter::PARTITION_WIDTH = 2.0;
const double DoomBspNodePainter::FRAME_WIDTH = 2.0;
const double DoomBspNodePainter::HEAD_LENGTH = 28.0;
const double DoomBspNodePainter::HEAD_WIDTH = 20.0;
const double DoomBspNodePainter::HEAD_PROPORTION = 0.5;
const double DoomBspNodePainter::LABEL_GAP = 8.0;
const ColorRgb DoomBspNodePainter::YELLOW(1.0, 1.0, 0.0);
const ColorRgb DoomBspNodePainter::CYAN(0.0, 1.0, 1.0);
const ColorRgb DoomBspNodePainter::MAGENTA(1.0, 0.0, 1.0);
const ColorRgb DoomBspNodePainter::WHITE(1.0, 1.0, 1.0);

void DoomBspNodePainter::paintNode(Gizmo3DDrawList *outRef, const DoomBspNode &node,
                                   const DoomBspPartitionLine *partitionRef, double height, const Camera &camera,
                                   const ColorRgb *rightColorRef, const ColorRgb *leftColorRef)
{
    const CameraRaySampler view(camera);
    const double nearPlane = camera.getNearPlaneDistance();
    ArrayList<Vector3Dd> triangles;

    addFrame(&triangles, node.getRightBounds(), height, view, nearPlane);
    addAll(outRef, &triangles, orYellow(rightColorRef));
    addFrame(&triangles, node.getLeftBounds(), height, view, nearPlane);
    addAll(outRef, &triangles, orYellow(leftColorRef));

    if (partitionRef != NULL)
    {
        addBand(&triangles, partitionRef->getStart(), partitionRef->getEnd(), height, PARTITION_WIDTH, FALSE, view,
                nearPlane);
        addAll(outRef, &triangles, CYAN);
    }

    addArrow(&triangles, node, height, view, nearPlane);
    const Vector2Dd origin = toPoint(node.getPartitionOrigin());
    const double half = ORIGIN_SIZE / 2.0 * unitsPerPixel(origin, height, view, nearPlane);
    addQuadrilateral(&triangles, height, Vector2Dd(origin.x() - half, origin.y() - half),
                     Vector2Dd(origin.x() + half, origin.y() - half), Vector2Dd(origin.x() + half, origin.y() + half),
                     Vector2Dd(origin.x() - half, origin.y() + half));
    addAll(outRef, &triangles, MAGENTA);
}

void DoomBspNodePainter::paintLabels(Gizmo2DDrawList *outRef, long index, BOOLEAN root, const DoomBspNode &node,
                                     double height, Camera *cameraRef, const ColorRgb *rightColorRef,
                                     const ColorRgb *leftColorRef)
{
    const Vector2Di &origin = node.getPartitionOrigin();
    Vector3Dd pixel;
    String rightText("right: ");
    String leftText("left: ");

    if (cameraRef->projectPoint(Vector3Dd(origin.x(), origin.y(), height), &pixel))
    {
        outRef->addOverlayLabel(pixel.x() + ORIGIN_SIZE / 2.0 + LABEL_GAP, pixel.y() + FONT_SIZE / 2.0,
                             getName(index, root), WHITE, FONT_SIZE, Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
    rightText += getChildName(node.getRightChild());
    leftText += getChildName(node.getLeftChild());
    addFrameLabel(outRef, node.getRightBounds(), rightText, orYellow(rightColorRef), height, cameraRef);
    addFrameLabel(outRef, node.getLeftBounds(), leftText, orYellow(leftColorRef), height, cameraRef);
}

String DoomBspNodePainter::getName(long index, BOOLEAN root)
{
    String name = String::valueOf(index);

    if (root)
    {
        name += " (root)";
    }
    return name;
}

String DoomBspNodePainter::getChildName(long child)
{
    String name;

    if (DoomBspNode::isLeaf(child))
    {
        name = "s";
    }
    name += String::valueOf(DoomBspNode::indexOf(child));
    return name;
}

const ColorRgb &DoomBspNodePainter::orYellow(const ColorRgb *colorRef)
{
    if (colorRef == NULL)
    {
        return YELLOW;
    }
    return *colorRef;
}

void DoomBspNodePainter::addFrameLabel(Gizmo2DDrawList *outRef, const Bounds2Di &bounds, const String &text,
                                       const ColorRgb &color, double height, Camera *cameraRef)
{
    Vector3Dd corner;

    if (cameraRef->projectPoint(Vector3Dd(bounds.getMinimum().x(), bounds.getMaximum().y(), height), &corner))
    {
        outRef->addOverlayLabel(corner.x() + LABEL_GAP, corner.y() + LABEL_GAP + FONT_SIZE, text, color, FONT_SIZE,
                             Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

void DoomBspNodePainter::addAll(Gizmo3DDrawList *outRef, ArrayList<Vector3Dd> *trianglesRef, const ColorRgb &color)
{
    outRef->addTriangles(*trianglesRef, color, 1.0);
    trianglesRef->clear();
}

void DoomBspNodePainter::addFrame(ArrayList<Vector3Dd> *trianglesRef, const Bounds2Di &bounds, double height,
                                  const CameraRaySampler &view, double nearPlane)
{
    int i;
    Vector2Dd corners[4];

    corners[0] = Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y());
    corners[1] = Vector2Dd(bounds.getMaximum().x(), bounds.getMinimum().y());
    corners[2] = Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y());
    corners[3] = Vector2Dd(bounds.getMinimum().x(), bounds.getMaximum().y());
    for (i = 0; i < 4; i++)
    {
        addBand(trianglesRef, corners[i], corners[(i + 1) % 4], height, FRAME_WIDTH, TRUE, view, nearPlane);
    }
}

void DoomBspNodePainter::addArrow(ArrayList<Vector3Dd> *trianglesRef, const DoomBspNode &node, double height,
                                  const CameraRaySampler &view, double nearPlane)
{
    const Vector2Dd origin = toPoint(node.getPartitionOrigin());
    const Vector2Dd tip = origin.add(toPoint(node.getPartitionDirection()));
    const double length = tip.subtract(origin).length();

    if (length == 0.0)
    {
        return;
    }
    const Vector2Dd along = tip.subtract(origin).multiply(1.0 / length);
    const Vector2Dd across(-along.y(), along.x());
    const double headLength =
        Math::min(HEAD_LENGTH * unitsPerPixel(tip, height, view, nearPlane), HEAD_PROPORTION * length);
    const double headHalfWidth = headLength * HEAD_WIDTH / HEAD_LENGTH / 2.0;
    const Vector2Dd base = tip.subtract(along.multiply(headLength));

    addBand(trianglesRef, origin, base, height, ARROW_WIDTH, FALSE, view, nearPlane);
    trianglesRef->add(at(tip, height));
    trianglesRef->add(at(base.add(across.multiply(headHalfWidth)), height));
    trianglesRef->add(at(base.subtract(across.multiply(headHalfWidth)), height));
}

void DoomBspNodePainter::addBand(ArrayList<Vector3Dd> *trianglesRef, const Vector2Dd &from, const Vector2Dd &to,
                                 double height, double width, BOOLEAN capped, const CameraRaySampler &view,
                                 double nearPlane)
{
    const double length = to.subtract(from).length();

    if (length == 0.0)
    {
        return;
    }
    const Vector2Dd along = to.subtract(from).multiply(1.0 / length);
    const Vector2Dd across(-along.y(), along.x());
    const double fromHalf = width / 2.0 * unitsPerPixel(from, height, view, nearPlane);
    const double toHalf = width / 2.0 * unitsPerPixel(to, height, view, nearPlane);
    Vector2Dd start = from;
    Vector2Dd end = to;
    if (capped)
    {
        start = from.subtract(along.multiply(fromHalf));
        end = to.add(along.multiply(toHalf));
    }

    addQuadrilateral(trianglesRef, height, start.subtract(across.multiply(fromHalf)),
                     end.subtract(across.multiply(toHalf)), end.add(across.multiply(toHalf)),
                     start.add(across.multiply(fromHalf)));
}

void DoomBspNodePainter::addQuadrilateral(ArrayList<Vector3Dd> *trianglesRef, double height, const Vector2Dd &a,
                                          const Vector2Dd &b, const Vector2Dd &c, const Vector2Dd &d)
{
    trianglesRef->add(at(a, height));
    trianglesRef->add(at(b, height));
    trianglesRef->add(at(c, height));
    trianglesRef->add(at(a, height));
    trianglesRef->add(at(c, height));
    trianglesRef->add(at(d, height));
}

double DoomBspNodePainter::unitsPerPixel(const Vector2Dd &point, double height, const CameraRaySampler &view,
                                         double nearPlane)
{
    const double pixel = view.getViewPlaneHeight() / Math::max(1.0, view.getViewportYSize());

    if (view.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL)
    {
        return pixel;
    }
    const double depth = at(point, height).subtract(view.getEyePosition()).dotProduct(view.getFront());
    return pixel * Math::max(nearPlane, depth);
}

Vector2Dd DoomBspNodePainter::toPoint(const Vector2Di &vector)
{
    return Vector2Dd(vector.x(), vector.y());
}

Vector3Dd DoomBspNodePainter::at(const Vector2Dd &point, double height)
{
    return Vector3Dd(point.x(), point.y(), height);
}
