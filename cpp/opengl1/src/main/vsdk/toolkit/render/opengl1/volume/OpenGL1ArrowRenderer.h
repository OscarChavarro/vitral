#ifndef __VITRAL_OPEN_GL_1_ARROW_RENDERER__
#define __VITRAL_OPEN_GL_1_ARROW_RENDERER__

#include "java/util/ArrayList.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.h"

class Arrow;
class Camera;
class Light;
class RendererConfiguration;
class SimpleMaterial;

/**
Renders an `Arrow` with the OpenGL 1.2 pipeline, in two ways: `draw` with its
own mesh of `SLICES` divisions (as needed by the gizmos, see
`GeometryTessellator::tessellateArrow`), and, through
`OpenGL1GeometryRenderer`, from the mesh built by `GeometryTessellator`
(cached by its parameters), that honors every bit of the
`RendererConfiguration` as the other geometries.

OpenGL 1.2 (fixed function) counterpart of Java's `Jogl4ArrowRenderer`,
mirroring `OpenGL4ArrowRenderer`.
*/
class OpenGL1ArrowRenderer {
public:
    static void draw(
        const Arrow* arrow,
        const Matrix4x4d& modelMatrix,
        const Matrix4x4d& projection,
        const Camera* camera,
        const java::ArrayList<Light*>& lights,
        const SimpleMaterial* material,
        const RendererConfiguration* quality);

    static void dispose();

private:
    static const int SLICES;
    static unsigned int displayListId;
    static int vertexCount;
    static bool initialized;

    static bool ensureMesh(const Arrow* arrow);
    static void uploadMesh(const TriangleArrayBuilder::TriangleArrays& mesh);
};

#endif
