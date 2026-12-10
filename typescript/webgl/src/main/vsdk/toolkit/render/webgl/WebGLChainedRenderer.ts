import type { Camera, RendererConfiguration } from "@vitral/base";

/**
Port of `cpp/opengl4` `OpenGL4ChainedRenderer`.

A link of a chain of responsibility of renderers: each link is responsible
for one kind of element of a scene (the background, the walls, the floors,
...), and a request (draw, release) is handled by every link in turn: a link
handles the part of the request it is responsible for, and then passes it to
the next link. A link may be a chain itself (a composite), and a chain can be
extended or changed by linking other renderers, without changing the links.
A link does not own the next one: whoever builds the links keeps them, and
they must outlive the chain.

The WebGL context is a parameter of each request, as in the other renderers
of this package, and drawing is asynchronous because a GLSL source arrives
over `fetch`.
*/
export abstract class WebGLChainedRenderer {
    // Null at the end of the chain
    private readonly next: WebGLChainedRenderer | null;

    protected constructor(inNext: WebGLChainedRenderer | null) {
        this.next = inNext;
    }

    /**
    The part of a draw request this link is responsible for.
    */
    protected abstract drawElements(
        gl: WebGL2RenderingContext,
        camera: Camera | null,
        quality: RendererConfiguration | null,
    ): Promise<void>;

    /**
    The part of a release request this link is responsible for: the GPU copies it keeps. PRE: the context that
    drew them is the given one.
    */
    protected abstract releaseElements(gl: WebGL2RenderingContext): void;

    /**
    Draws what this link is responsible for, and then passes the request on.
    */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera | null,
        quality: RendererConfiguration | null,
    ): Promise<void> {
        await this.drawElements(gl, camera, quality);
        if (this.next !== null) {
            await this.next.draw(gl, camera, quality);
        }
    }

    /**
    Releases the GPU copies of this link, and then passes the request on. PRE: the context that drew them is the
    given one.
    */
    public release(gl: WebGL2RenderingContext): void {
        this.releaseElements(gl);
        if (this.next !== null) {
            this.next.release(gl);
        }
    }
}
