#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"
#include "viewer/PlayerArrow.h"

const double PlayerArrow::LENGTH = 192.0;
const double PlayerArrow::SHAFT_WIDTH = 48.0;
const double PlayerArrow::HEAD_WIDTH = 128.0;
const double PlayerArrow::HEAD_LENGTH = 80.0;
const double PlayerArrow::THICKNESS = 32.0;
const double PlayerArrow::LIFT = 2.0;
const double PlayerArrow::LIGHT_DISTANCE = 100.0;


PlayerArrow::PlayerArrow()
    : solid(createSolid()), material(createMaterial()), quality(createQuality())
{
}

PlayerArrow::~PlayerArrow()
{
    delete solid;
}

/**
The outline of the arrow, counterclockwise seen from +Z, is a lamina of one face (vertex 1 with `mvfs`, the next
ones with `smev` and the face closed with `smef`), whose face 1 is swept up to make the block
*/
PolyhedralBoundedSolid *PlayerArrow::createSolid()
{
    const double tail = -LENGTH / 2.0;
    const double tip = LENGTH / 2.0;
    const double headBase = tip - HEAD_LENGTH;
    ArrayList<Vector3Dd> outline;

    outline.add(Vector3Dd(tail, -SHAFT_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(headBase, -SHAFT_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(headBase, -HEAD_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(tip, 0.0, 0.0));
    outline.add(Vector3Dd(headBase, HEAD_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(headBase, SHAFT_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(tail, SHAFT_WIDTH / 2.0, 0.0));

    const long count = ((long)(outline.size()));
    PolyhedralBoundedSolid *arrow = new PolyhedralBoundedSolid();

    PolyhedralBoundedSolidEulerOperators::mvfs(arrow, outline.get(0), 1, 1);
    for (long i = 1; i < count; i++)
    {
        PolyhedralBoundedSolidEulerOperators::smev(arrow, 1, (int)i, (int)(i + 1), outline.get(i));
    }
    PolyhedralBoundedSolidEulerOperators::smef(arrow, 1, (int)count, 1, 2);

    Matrix4x4d sweep;
    sweep = sweep.translation(0.0, 0.0, THICKNESS);
    PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(arrow, arrow->findFace(1), sweep);
    return arrow;
}

/**
Yellow: dark where the light does not reach, bright where it does
*/
SimpleMaterial PlayerArrow::createMaterial()
{
    const ColorRgb yellow(1.0, 0.85, 0.0);

    return SimpleMaterial("playerArrow", ColorRgb(0.45, 0.38, 0.0), yellow, ColorRgb(0.0, 0.0, 0.0), FALSE, 0.0, 0.0,
                          1.0, 1.0);
}

/**
Flat faces, each with one color, so that the top and the sides of the block look different
*/
RendererConfiguration PlayerArrow::createQuality()
{
    RendererConfiguration arrowQuality;

    arrowQuality.setShadingType(RendererConfiguration::SHADING_TYPE_FLAT);
    arrowQuality.setSurfaces(TRUE);
    arrowQuality.setWires(FALSE);
    arrowQuality.setTexture(FALSE);
    return arrowQuality;
}

/**
The model matrix turns the arrow to the angle of the player (a turn is 2^32 units of `angle_t`) and moves it to its
feet. A white light over the arrow and to the south west of it, where the free camera looks from, lights the top
and the sides that face the camera; the others are darker
*/
void PlayerArrow::draw(Camera *camera, const DoomPlayerMotion &player)
{
    const DoomBody &body = player.getBody();
    const double unit = ((double)(FixedPointDefs::FRACUNIT));
    const double angle = ((double)(body.getAngle())) * 2.0 * acos(-1.0) / 4294967296.0;
    Matrix4x4d translation;
    Matrix4x4d rotation;

    translation = translation.translation(body.getX() / unit, body.getY() / unit, body.getZ() / unit + LIFT);
    rotation = rotation.axisRotation(angle, 0.0, 0.0, 1.0);
    PointLight light(Vector3Dd(body.getX() / unit - LIGHT_DISTANCE, body.getY() / unit - 2.0 * LIGHT_DISTANCE,
                               body.getZ() / unit + 4.0 * LIGHT_DISTANCE),
                     ColorRgb(1.0, 1.0, 1.0));
    ArrayList<Light *> lights;

    lights.add(&light);
    glClear(GL_DEPTH_BUFFER_BIT);
    // C++ port note: OpenGL1GeometryRenderer draws the solid (there is no
    // OpenGL1PolyhedralBoundedSolidRenderer), without texture
    const Matrix4x4d place = translation.multiply(rotation);
    OpenGL1GeometryRenderer::draw(solid, camera, &lights, &material, &quality, NULL, NULL, place);
}

void PlayerArrow::dispose()
{
    OpenGL1GeometryRenderer::dispose();
}
