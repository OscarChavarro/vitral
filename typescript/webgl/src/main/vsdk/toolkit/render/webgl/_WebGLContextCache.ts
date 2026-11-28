/**
Generation of each context: bumped when its canvas restores a lost context.
*/
const generations = new WeakMap<WebGL2RenderingContext, number>();

/**
The number of times the canvas of a context has restored it; a GL object
created at another generation no longer exists.
*/
export function _webGLContextGeneration(gl: WebGL2RenderingContext): number {
    return generationOf(gl);
}

function generationOf(gl: WebGL2RenderingContext): number {
    let generation = generations.get(gl);
    if (generation === undefined) {
        generation = 0;
        generations.set(gl, generation);
        // A restored context keeps its JavaScript object but none of its GL
        // objects. The listener captures, so it runs before the application's
        // own `webglcontextrestored` listeners, whatever their order: those
        // create their objects again and must not be served the lost ones.
        const canvas = gl.canvas as Partial<EventTarget> | null;
        canvas?.addEventListener?.(
            "webglcontextrestored",
            () => {
                generations.set(gl, (generations.get(gl) ?? 0) + 1);
            },
            { capture: true },
        );
    }
    return generation;
}

/**
Per-context state of a renderer, with the `WeakMap` API. It plays the part of
the static `int` object names of the JOGL renderers, which are per process.

A WebGL context can be lost and restored. The restored context is the same
`WebGL2RenderingContext` object, but every program, buffer, vertex array and
texture created before is gone. JOGL calls `GLEventListener.init` again on a
new context, and its renderers create their objects again. Here an entry
created before the last `webglcontextrestored` event of the context's canvas
is treated as absent, so the renderer creates its objects again on the next
use.
*/
export class _WebGLContextCache<V> {
    private readonly entries = new WeakMap<WebGL2RenderingContext, { generation: number; value: V }>();

    public get(gl: WebGL2RenderingContext): V | undefined {
        const entry = this.entries.get(gl);
        if (entry === undefined) return undefined;
        if (entry.generation !== generationOf(gl)) {
            this.entries.delete(gl);
            return undefined;
        }
        return entry.value;
    }

    public has(gl: WebGL2RenderingContext): boolean {
        return this.get(gl) !== undefined;
    }

    public set(gl: WebGL2RenderingContext, value: V): this {
        this.entries.set(gl, { generation: generationOf(gl), value });
        return this;
    }

    public delete(gl: WebGL2RenderingContext): boolean {
        return this.entries.delete(gl);
    }
}
