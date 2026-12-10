#ifndef __OPENGL1_CUBEMAP_BG_RENDERER__
#define __OPENGL1_CUBEMAP_BG_RENDERER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl1/OpenGL1ChainedRenderer.h"

class Camera;
class CubemapBackground;
class RendererConfiguration;
class RGBImageUncompressed;
class TriangleMesh;

/**
Draws a CubemapBackground of VITRAL, as VITRAL opengl1 has no renderer of
it: its six faces, textured without light, on a cube around the camera
(inside its near and far planes), and then clears the depth buffer, so
that what is drawn next covers it. Each face is shown as
CubemapBackground::colorInDireccion reads it. It is the first link of a
chain of renderers (OpenGL1ChainedRenderer): the next links draw the scene
in front of it.

The mesh renderer of VITRAL takes RGB textures: the constructor makes RGB
copies of the RGBA faces, that do not follow later changes of them. Their GPU
copies are kept by VITRAL (see OpenGL1DoomRenderer::dispose).
*/
class OpenGL1CubemapBackgroundRenderer : public OpenGL1ChainedRenderer
{
  private:
    enum { FACES = 6 };

    /**
    The point of the cube of side 2 where the texel (u, v) of a face is, u to
    the right and v down in [0, 1], in the order of the faces of
    CubemapBackground: front +y, right +x, back -y, left -x, down -z and up +z
    */
    static Vector3Dd pointOf(long face, double u, double v);

    /**
    The face as a quad facing the center of the cube
    */
    static TriangleMesh *quadOf(long face);

    /**
    An RGB copy of the image, or null
    */
    static RGBImageUncompressed *rgbOf(const RGBAImageUncompressed *image);

    ArrayList<RGBImageUncompressed *> faces;
    ArrayList<TriangleMesh *> meshes;

  protected:
    /**
    Draws the faces when the textures of the configuration are on; nothing otherwise
    */
    void drawElements(Camera *camera, const RendererConfiguration *quality);
    void releaseElements();

  public:
    /**
    The renderer of a background, followed by a next link (or null)
    */
    OpenGL1CubemapBackgroundRenderer(const CubemapBackground &background, OpenGL1ChainedRenderer *inNext);
    ~OpenGL1CubemapBackgroundRenderer();
};

#endif
