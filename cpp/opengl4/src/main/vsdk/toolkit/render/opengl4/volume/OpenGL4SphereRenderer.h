#ifndef __OPEN_GL_4_SPHERE_RENDERER__
#define __OPEN_GL_4_SPHERE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class Sphere;
class Light;
class SimpleMaterial;
class RendererConfiguration;
class RGBImageUncompressed;
class Camera;

class OpenGL4SphereRenderer {
public:
    /// Divisions around the axis of a sphere drawn with the default tessellation
    static const int SLICES = 32;

    static void draw(
        const Sphere* sphere,
        const Camera* camera,
        const java::ArrayList<Light*>* lights,
        const SimpleMaterial* material,
        const RendererConfiguration* quality,
        RGBImageUncompressed* textureMap,
        RGBImageUncompressed* bumpMapHeightRgb,
        const Matrix4x4d& modelRotation,
        int meridians,
        int parallels);

    static void dispose();

private:
    static unsigned int vao;
    static unsigned int vboPositions;
    static unsigned int vboNormals;
    static unsigned int vboUvs;
    static unsigned int vboTangents;
    static unsigned int vboBinormals;

    static int cachedMeridians;
    static int cachedParallels;
    static unsigned int vertexCount;

    static bool initProgramIfNeeded();
    static bool buildSphereMeshIfNeeded(int meridians, int parallels);
    static void setUniform3f(unsigned int program, const char* name, const Vector3Dd& v);
    static void setUniform3f(unsigned int program, const char* name, const ColorRgb& c);
    static void setUniform1i(unsigned int program, const char* name, int v);
    static void setUniform1f(unsigned int program, const char* name, float v);
    static void configureMicrofacetUniforms(unsigned int programId, const SimpleMaterial* material);
};

#endif
