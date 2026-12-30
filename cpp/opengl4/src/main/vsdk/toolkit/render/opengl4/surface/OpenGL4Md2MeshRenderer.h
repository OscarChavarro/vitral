#ifndef __OPEN_GL_4_MD2_MESH_RENDERER__
#define __OPEN_GL_4_MD2_MESH_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

class Camera;
class Image;
class Light;
class Md2Mesh;
class RendererConfiguration;
class SimpleMaterial;

/**
Draws the current pose of an animated `Md2Mesh` (built by
`Md2FrameBuilder`) with the GL4 pipeline: surfaces, wires and points.

C++ port of Java's `vsdk.toolkit.render.jogl.surface.Jogl4Md2MeshRenderer`.
*/
class OpenGL4Md2MeshRenderer {
public:
    static void initGL(Md2Mesh* md2Mesh);

    static void draw(Md2Mesh* md2Mesh, Camera* camera, const Light* light,
                     const RendererConfiguration* quality,
                     double xTranslation);

    static void dispose();

private:
    static const float SURFACE_POLYGON_OFFSET_FACTOR;
    static const float SURFACE_POLYGON_OFFSET_UNITS;
    static const float LINE_POLYGON_OFFSET_FACTOR;
    static const float LINE_POLYGON_OFFSET_UNITS;

    static unsigned int vaoId;
    static unsigned int positionVboId;
    static unsigned int normalVboId;
    static unsigned int uvVboId;
    static int vertexCount;
    static int textureId;
    static Image* textureOwner;
    static bool initialized;

    static void configureProgram(unsigned int program, const Matrix4x4d& mvp,
        const Matrix4x4d& model, const Matrix4x4d& modelIT, Camera* camera,
        const Light* light, const SimpleMaterial& material,
        const RendererConfiguration* quality, bool withTexture);
    static int updateTexture(Md2Mesh* md2Mesh);
    static void uploadFrame(const java::ArrayList<float>& positions,
                            const java::ArrayList<float>& normals,
                            const java::ArrayList<float>& uvs);
    static void render();

    OpenGL4Md2MeshRenderer();
};

#endif
