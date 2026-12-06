import { LightGizmoStyle, type Light } from "@vitral/base";
import { WebGLLightRenderer } from "../../../render/webgl/WebGLLightRenderer.js";
import { WebGLMd2MeshRenderer } from "../../../render/webgl/surface/WebGLMd2MeshRenderer.js";
import type { Md2ViewerModel } from "./Md2ViewerModel.js";
import { Md2ViewerSelectionGeometry } from "./Md2ViewerSelectionGeometry.js";
import { WebGLMd2ViewerHudRenderer } from "./WebGLMd2ViewerHudRenderer.js";
import { WebGLMd2ViewerSelectionRenderer } from "./WebGLMd2ViewerSelectionRenderer.js";

/**
Draws the scene of `Md2AssetViewer`: the MD2 mesh lit by the first light,
the element of the model the host selected, the lights as billboards, and
the HUD. While an element is selected, the mesh is drawn with an opacity of
`WebGLMd2ViewerSelectionRenderer.SURFACE_OPACITY` over a first pass of the
selection, so the parts of the selection that the model hides show through. It comes from the
`Jogl4DebuggerRenderer` of `java/testsuite/Jogl4Examples/MD2Example`.

A browser fetches GLSL sources, and a frame must not wait for the network,
because the drawing buffer is presented and cleared at task boundaries; so
`init` compiles every program before the first frame, and `display` is
asynchronous because the renderers it calls are.
*/
export class WebGLMd2ViewerRenderer {
    private readonly hudRenderer: WebGLMd2ViewerHudRenderer;

    public constructor(private readonly model: Md2ViewerModel) {
        this.hudRenderer = new WebGLMd2ViewerHudRenderer(model);
    }

    public async init(gl: WebGL2RenderingContext): Promise<void> {
        WebGLMd2MeshRenderer.initGL(gl, this.model.getMd2Mesh());
        await WebGLMd2MeshRenderer.prepare(gl);
        await WebGLMd2ViewerSelectionRenderer.prepare(gl);
        await this.hudRenderer.prepare(gl);
    }

    public async display(gl: WebGL2RenderingContext): Promise<void> {
        gl.enable(gl.DEPTH_TEST);
        gl.clearColor(0.5, 0.5, 0.9, 1.0);
        gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
        const lights: Light[] = this.model.getLights();
        const selection = this.model.getSelection();
        const geometry =
            selection === null ? null : Md2ViewerSelectionGeometry.build(this.model.getMd2Mesh(), selection);
        if (lights.length !== 0 && this.model.getMd2Mesh().numFrames > 0) {
            if (geometry !== null) {
                await WebGLMd2ViewerSelectionRenderer.drawUnderlay(gl, this.model.getCamera(), geometry);
                WebGLMd2ViewerSelectionRenderer.beginTranslucentSurface(gl);
            }
            await WebGLMd2MeshRenderer.draw(
                gl,
                this.model.getMd2Mesh(),
                this.model.getCamera(),
                lights[0]!,
                this.model.getQualitySelection(),
                0,
            );
            if (geometry !== null) {
                WebGLMd2ViewerSelectionRenderer.endTranslucentSurface(gl);
                await WebGLMd2ViewerSelectionRenderer.draw(gl, this.model.getCamera(), geometry);
            }
            for (const light of lights) {
                await WebGLLightRenderer.draw(gl, light, this.model.getCamera(), LightGizmoStyle.OMNI_BILLBOARD);
            }
        }
        await this.hudRenderer.draw(gl, geometry);
    }

    public reshape(gl: WebGL2RenderingContext, width: number, height: number): void {
        gl.viewport(0, 0, width, height);
        this.model.getCamera().updateViewportResize(width, height);
    }

    public dispose(gl: WebGL2RenderingContext): void {
        WebGLMd2MeshRenderer.dispose(gl);
        this.hudRenderer.dispose(gl);
    }
}
