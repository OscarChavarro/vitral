/**
Recovery of a lost WebGL context, for viewers.

JOGL recreates a lost OpenGL context by itself and calls the program's
`GLEventListener.init` on the new one. A browser restores a lost WebGL
context only when the page cancels the `webglcontextlost` event, and then
fires `webglcontextrestored` on the same context object, with none of its GL
objects left. `attach` cancels the loss and, on restoration, runs the GL
initialization again and asks for a frame. The renderers of `@vitral/webgl`
drop the objects they created before the restoration by themselves.
*/
export class WebGLContextRecovery {
    /**
    @param canvas the canvas whose context is recovered
    @param reinitialize the GL initialization, run again on the restored context
    @param redraw asks for a frame once the context is ready again
    @param report shows an initialization failure
    @returns a function that removes the listeners
    */
    public static attach(
        canvas: HTMLCanvasElement,
        reinitialize: () => void | Promise<void>,
        redraw: () => void,
        report: (error: unknown) => void,
    ): () => void {
        const onLost = (event: Event): void => event.preventDefault();
        const onRestored = (): void => {
            void (async (): Promise<void> => {
                try {
                    await reinitialize();
                    redraw();
                } catch (error: unknown) {
                    report(error);
                }
            })();
        };
        canvas.addEventListener("webglcontextlost", onLost);
        canvas.addEventListener("webglcontextrestored", onRestored);
        return (): void => {
            canvas.removeEventListener("webglcontextlost", onLost);
            canvas.removeEventListener("webglcontextrestored", onRestored);
        };
    }
}
