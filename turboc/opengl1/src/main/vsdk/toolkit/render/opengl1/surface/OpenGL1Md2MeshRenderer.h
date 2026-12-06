#ifndef __OPEN_GL_1_MD2_MESH_RENDERER__
#define __OPEN_GL_1_MD2_MESH_RENDERER__

#include "vsdk/toolkit/common/VSDK.h"

class Camera;
class Light;
class Md2Mesh;
class RendererConfiguration;

/**
Draws the current pose of an animated `Md2Mesh` (built by `Md2FrameBuilder`)
with the OpenGL 1.2 fixed function pipeline: surfaces lit by one light and
textured with the first skin, wires and points, following the
`RendererConfiguration`.

The pose changes on every frame, so its vertices go to OpenGL as client
side vertex arrays, without display lists.

OpenGL 1.2 counterpart of Java's `Jogl4Md2MeshRenderer` (jogl4), with the
fixed function state of `OpenGL1RendererConfigurationStateSelector` instead
of its GLSL programs.
*/
class OpenGL1Md2MeshRenderer {
public:
    /**
    @param md2Mesh the model, in its current pose
    @param camera the camera that views it
    @param light the light of the surfaces
    @param quality the passes to draw (surfaces, wires, points, texture,
    shading type)
    @param xTranslation a translation of the model along x
    */
    static void draw(Md2Mesh *md2Mesh, Camera *camera, Light *light,
                     const RendererConfiguration *quality, double xTranslation);

    /**
    Releases the texture of the skin.
    PRE: the OpenGL context that created it is current.
    */
    static void dispose();

private:
    OpenGL1Md2MeshRenderer();
};

#endif
