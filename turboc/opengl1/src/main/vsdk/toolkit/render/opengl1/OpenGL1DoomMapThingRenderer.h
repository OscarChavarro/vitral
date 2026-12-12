#ifndef __OPN_GL_1_DOOM_THING_RNDR__
#define __OPN_GL_1_DOOM_THING_RNDR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"

class Camera;
class DoomMapThingPainter;

/**
The OpenGL 1 member of the family of the `DoomMapThingRenderer`s (`Jogl4DoomMapThingRenderer`,
`Jogl2DoomMapThingRenderer`, `WebGLDoomMapThingRenderer`, `OpenGL4DoomMapThingRenderer`,
`OpenGL1DoomMapThingRenderer`).

Draws a thing of a map of the Doom engine in the scene of the map: the block that `DoomMapThingPainter` makes for its
category, turned to its angle and standing at its place. A white light over the block and to the south west of it,
where the free camera looks from, lights the top and the sides that face the camera; the others are darker. It draws
with the depth buffer as it is: whoever calls it clears it first to draw the block over what was drawn before.

C++ port note: counterpart, for the fixed function pipeline, of Java's
`vsdk.toolkit.render.jogl.Jogl4DoomMapThingRenderer`; OpenGL1GeometryRenderer
draws the solid (there is no OpenGL1PolyhedralBoundedSolidRenderer), without
texture.
*/
class OpenGL1DoomMapThingRenderer {
public:
    /**
    Draws the block of a category at a place, facing an angle. PRE: an OpenGL 1 context is current.
    @param painter the blocks, of the size to draw
    @param category the category of the thing
    @param x where the thing is, in map units
    @param y where the thing is, in map units
    @param z the height of the floor under the thing, in map units
    @param angle the angle the thing faces, in radians counterclockwise from +X
    */
    static void draw(Camera* camera, DoomMapThingPainter* painter, DoomMapThingCategory category,
                     double x, double y, double z, double angle);

    /**
    Releases the GPU objects of the blocks. PRE: the OpenGL context that drew them is current.

    C++ port note: the meshes of the solids are kept by OpenGL1GeometryRenderer,
    which releases them all
    */
    static void release();
};

#endif
