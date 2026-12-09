#ifndef __OPENGL4_CUBEMAP_BACKGROUND_RENDERER__
#define __OPENGL4_CUBEMAP_BACKGROUND_RENDERER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl4/OpenGL4ChainedRenderer.h"

class Camera;
class CubemapBackground;
class RendererConfiguration;
class RGBImageUncompressed;
class TriangleMesh;

/**
Draws a CubemapBackground of VITRAL, as VITRAL opengl4 has no renderer of
it: its six faces, textured without light, on a cube around the camera
(inside its near and far planes), and then clears the depth buffer, so
that what is drawn next covers it. Each face is shown as
CubemapBackground::colorInDireccion reads it. It is the first link of a
chain of renderers (OpenGL4ChainedRenderer): the next links draw the scene
in front of it.

The mesh renderer of VITRAL takes RGB textures: the constructor makes RGB
copies of the RGBA faces, that do not follow later changes of them. Their GPU
copies are kept by VITRAL (see OpenGL4DoomRenderer::dispose).
*/
class OpenGL4CubemapBackgroundRenderer : public OpenGL4ChainedRenderer
{
  private:
    static constexpr int FACES = 6;

    /**
    The point of the cube of side 2 where the texel (u, v) of a face is, u to
    the right and v down in [0, 1], in the order of the faces of
    CubemapBackground: front +y, right +x, back -y, left -x, down -z and up +z
    */
    static Vector3Dd pointOf(int face, double u, double v);

    /**
    The face as a quad facing the center of the cube
    */
    static TriangleMesh *quadOf(int face);

    /**
    An RGB copy of the image, or null
    */
    static RGBImageUncompressed *rgbOf(const RGBAImageUncompressed *image);

    java::ArrayList<RGBImageUncompressed *> faces;
    java::ArrayList<TriangleMesh *> meshes;

  protected:
    /**
    Draws the faces when the textures of the configuration are on; nothing otherwise
    */
    void drawElements(Camera *camera, const RendererConfiguration *quality) override;
    void releaseElements() override;

  public:
    /**
    The renderer of a background, followed by a next link (or null)
    */
    OpenGL4CubemapBackgroundRenderer(const CubemapBackground &background, OpenGL4ChainedRenderer *inNext);
    ~OpenGL4CubemapBackgroundRenderer() override;
};

#endif
