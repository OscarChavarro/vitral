#ifndef __OPENGL1_CHAINED_RENDERER__
#define __OPENGL1_CHAINED_RENDERER__

class Camera;
class RendererConfiguration;

/**
A link of a chain of responsibility of renderers: each link is responsible
for one kind of element of a scene (the background, the walls, the floors,
...), and a request (draw, release) is handled by every link in turn: a link
handles the part of the request it is responsible for, and then passes it to
the next link. A link may be a chain itself (a composite), and a chain can be
extended or changed by linking other renderers, without changing the links.

A link does not own the next one: whoever builds the links keeps them, and
they must outlive the chain.
*/
class OpenGL1ChainedRenderer
{
  private:
    // Null at the end of the chain
    OpenGL1ChainedRenderer *next;

    OpenGL1ChainedRenderer(const OpenGL1ChainedRenderer &other);
    OpenGL1ChainedRenderer &operator=(const OpenGL1ChainedRenderer &other);

  protected:
    explicit OpenGL1ChainedRenderer(OpenGL1ChainedRenderer *inNext);

    /**
    The part of a draw request this link is responsible for. PRE: an OpenGL 1 context is current.
    */
    virtual void drawElements(Camera *camera, const RendererConfiguration *quality) = 0;
    /**
    The part of a release request this link is responsible for: the GPU copies it keeps. PRE: the OpenGL
    context that drew them is current.
    */
    virtual void releaseElements() = 0;

  public:
    virtual ~OpenGL1ChainedRenderer();

    /**
    Draws what this link is responsible for, and then passes the request on. PRE: an OpenGL 1 context is current.
    */
    void draw(Camera *camera, const RendererConfiguration *quality);
    /**
    Releases the GPU copies of this link, and then passes the request on. PRE: the OpenGL context that drew them
    is current.
    */
    void release();
};

#endif
