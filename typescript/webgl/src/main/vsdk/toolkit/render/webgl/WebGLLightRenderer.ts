import {
    Camera,
    ColorRgb,
    Gizmo3DDrawList,
    LightGizmo3DPainter,
    LightGizmoStyle,
    Light,
    Matrix4x4d,
    PointLight,
    Vector3Dd,
} from "@vitral/base";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4LightRenderer`.

Both gizmo styles are the Java ones: the three-axis cross, and the omni
billboard whose line pattern comes from `LightGizmoOmniBillboard` and is mapped
onto the camera-facing plane. The screen-size calculation, including its
orthogonal and perspective branches, is `LightGizmoOmniBillboard`'s, shared
with the picking of lights.

Two runtime boundaries are crossed:

  - Java keeps the active-light table in a static `LinkedHashMap`, because a
    JOGL application owns a single `GL4` context for its whole life. A browser
    page can hold several independent contexts, so the table is held per
    context in a `WeakMap`, as the rest of `@vitral/webgl` already does. The
    insertion-ordered iteration a `LinkedHashMap` guarantees is what a JavaScript
    `Map` gives for free.
  - `Jogl4LineRenderer.drawLines` is asynchronous here, because a browser
    reaches a shader source over `fetch`, so `draw` is asynchronous too.

Java's overload that takes the loose `GL` interface and checks `gl.isGL4()`
before narrowing has no counterpart: WebGL2 is the only context this package
draws into, so `WebGL2RenderingContext` is already the narrowed type.
*/
export class WebGLLightRenderer {
    private static readonly activeLights = new _WebGLContextCache<Map<number, Light>>();
    private static scale = 1.0;

    private constructor() {}

    public static activate(gl: WebGL2RenderingContext, light: Light | null): void {
        if (light === null) {
            return;
        }
        let table = WebGLLightRenderer.activeLights.get(gl);
        if (table === undefined) {
            table = new Map<number, Light>();
            WebGLLightRenderer.activeLights.set(gl, table);
        }
        table.set(light.getId(), light.copy());
    }

    /**
    Forgets all the lights activated so far, so `getActiveLights` reports
    the default light until other lights are activated.
    @param gl WebGL context
    */
    public static deactivateAll(gl: WebGL2RenderingContext): void {
        WebGLLightRenderer.activeLights.get(gl)?.clear();
    }

    /**
    Draws the gizmo of a light. A selected light is drawn in the selection
    color and with thicker lines, instead of with its own emission color
    (Java's overloads are one method with optional arguments).
    @param gl WebGL context
    @param light light to draw
    @param camera camera that views the light
    @param lightGizmoStyle shape of the gizmo
    @param selected true if the light is selected
    */
    public static async draw(
        gl: WebGL2RenderingContext,
        light: Light | null,
        camera: Camera | null = null,
        lightGizmoStyle: LightGizmoStyle = LightGizmoStyle.CROSS,
        selected: boolean = false,
    ): Promise<void> {
        if (light === null) {
            return;
        }
        const viewport = gl.getParameter(gl.VIEWPORT) as Int32Array;
        const viewportWidth: number = Math.max(viewport[2] ?? 1, 1);
        const viewportHeight: number = Math.max(viewport[3] ?? 1, 1);
        let modelViewProjection: Matrix4x4d = Matrix4x4d.identityMatrix();

        if (camera !== null) {
            camera.updateViewportResize(viewportWidth, viewportHeight);
            modelViewProjection = camera.calculateProjectionMatrix();
        }
        const lines = new Gizmo3DDrawList();

        LightGizmo3DPainter.paint(
            lines,
            light,
            camera,
            lightGizmoStyle,
            selected,
            viewportWidth,
            viewportHeight,
            WebGLLightRenderer.scale,
        );
        await WebGLLineRenderer.drawLineList(gl, modelViewProjection, lines);
    }

    public static getScale(): number {
        return WebGLLightRenderer.scale;
    }

    public static setScale(newScale: number): void {
        WebGLLightRenderer.scale = newScale;
    }

    public static getActiveLights(gl: WebGL2RenderingContext): Light[] {
        const table = WebGLLightRenderer.activeLights.get(gl);
        if (table === undefined || table.size === 0) {
            return [WebGLLightRenderer.defaultLight()];
        }

        const out: Light[] = [];
        for (const light of table.values()) {
            out.push(light.copy());
        }
        return out;
    }

    private static defaultLight(): Light {
        const light: Light = new PointLight(new Vector3Dd(10, 10, 10), new ColorRgb(1, 1, 1));
        light.setId(0);
        return light;
    }
}
