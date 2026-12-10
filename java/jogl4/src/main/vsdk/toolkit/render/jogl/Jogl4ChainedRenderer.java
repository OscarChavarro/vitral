package vsdk.toolkit.render.jogl;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.material.RendererConfiguration;

/**
A link of a chain of responsibility of renderers: each link is responsible
for one kind of element of a scene (the background, the walls, the floors,
...), and a request (draw, release) is handled by every link in turn: a link
handles the part of the request it is responsible for, and then passes it to
the next link. A link may be a chain itself (a composite), and a chain can be
extended or changed by linking other renderers, without changing the links.

A link does not own the next one: whoever builds the links keeps them.
*/
public abstract class Jogl4ChainedRenderer
{
    // Null at the end of the chain
    private final Jogl4ChainedRenderer next;

    protected Jogl4ChainedRenderer(Jogl4ChainedRenderer inNext)
    {
        next = inNext;
    }

    /**
    The part of a draw request this link is responsible for. PRE: an OpenGL 4 context is current.
    */
    protected abstract void drawElements(GL4 gl, Camera camera, RendererConfiguration quality);

    /**
    The part of a release request this link is responsible for: the GPU copies it keeps. PRE: the OpenGL
    context that drew them is current.
    */
    protected abstract void releaseElements(GL4 gl);

    /**
    Draws what this link is responsible for, and then passes the request on. PRE: an OpenGL 4 context is current.
    */
    public void draw(GL4 gl, Camera camera, RendererConfiguration quality)
    {
        drawElements(gl, camera, quality);
        if ( next != null ) {
            next.draw(gl, camera, quality);
        }
    }

    /**
    Releases the GPU copies of this link, and then passes the request on. PRE: the OpenGL context that drew them
    is current.
    */
    public void release(GL4 gl)
    {
        releaseElements(gl);
        if ( next != null ) {
            next.release(gl);
        }
    }
}
