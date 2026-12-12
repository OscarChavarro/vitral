#ifndef __OPEN_GL_1_DOOM_MAP_THING_RENDERER__
#define __OPEN_GL_1_DOOM_MAP_THING_RENDERER__

#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"

class Camera;
class DoomMapThingPainter;

/**
The OpenGL 1 (fixed pipeline) member of the family of the `DoomMapThingRenderer`s (`Jogl4DoomMapThingRenderer`,
`Jogl2DoomMapThingRenderer`, `WebGLDoomMapThingRenderer`, `OpenGL4DoomMapThingRenderer`,
`OpenGL1DoomMapThingRenderer`).

Draws a thing of a map of the Doom engine in the scene of the map: the block that `DoomMapThingPainter` makes for its
category, turned to its angle and standing at its place, with `OpenGL1PolyhedralBoundedSolidRenderer`. A white light
over the block and to the south west of it, where the free camera looks from, lights the top and the sides that face
the camera; the others are darker. It draws with the depth buffer as it is: whoever calls it clears it first to draw
the block over what was drawn before.

C++ counterpart, for the fixed function pipeline, of Java's
`vsdk.toolkit.render.jogl.Jogl2DoomMapThingRenderer`.
C++ port note: the OpenGL context is the current one (there is no `gl`
parameter), and the light, the material and the model matrix go to
`OpenGL1PolyhedralBoundedSolidRenderer` as parameters (as in
`OpenGL4DoomMapThingRenderer`), where Java's sets them by hand in the state
of the fixed pipeline.
*/
class OpenGL1DoomMapThingRenderer {
public:
    /**
    Draws the block of a category at a place, facing an angle. PRE: an OpenGL context is current.
    @param painter the blocks, of the size to draw
    @param category the category of the thing
    @param x where the thing is, in map units
    @param y where the thing is, in map units
    @param z the height of the floor under the thing, in map units
    @param angle the angle the thing faces, in radians counterclockwise from +X
    */
    static void draw(Camera* camera, DoomMapThingPainter& painter, DoomMapThingCategory category,
                     double x, double y, double z, double angle);

    /**
    Releases the GPU objects of the blocks. The fixed pipeline keeps none:
    `OpenGL1PolyhedralBoundedSolidRenderer` tessellates a block and releases
    it each time it draws it, so there is nothing to release; it is kept so
    that every member of the family has the same methods.
    */
    static void release();

private:
    OpenGL1DoomMapThingRenderer();
};

#endif
