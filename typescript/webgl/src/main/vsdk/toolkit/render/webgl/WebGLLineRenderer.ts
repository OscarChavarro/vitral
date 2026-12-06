import { Gizmo3DDrawList, Matrix4x4d, ThickLineTessellator } from "@vitral/base";
import { WebGLShaderProgramUtil } from "./WebGLShaderProgramUtil.js";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

interface LineRendererResources {
    program: WebGLProgram;
    vertexArray: WebGLVertexArrayObject;
    positionBuffer: WebGLBuffer;
    colorBuffer: WebGLBuffer;
    mvpLocation: WebGLUniformLocation;
    depthBiasLocation: WebGLUniformLocation;
    pointSizeLocation: WebGLUniformLocation | null;
}

/**
Port of `vsdk.toolkit.render.jogl.Jogl4LineRenderer`.

Draws sets of colored segments (and points). The two drawing paths of the
segments are the Java ones: a line one pixel wide or thinner goes
straight to `GL_LINES`, and a thicker one is drawn as the triangles of
`ThickLineTessellator`, because a wide `glLineWidth` is not portable.

Three runtime boundaries are crossed:

  - Java keeps the program and the two buffers in static fields, because a JOGL
    application owns a single `GL4` context for its whole life. A browser page
    can hold several independent `WebGL2RenderingContext` objects, so the
    resources are held per context in a `WeakMap`, as the rest of
    `@vitral/webgl` already does.
  - Java compiles the program inside `ensureInitialized`, which it can do
    because reading a shader file is synchronous. Here a shader source arrives
    over `fetch`, so both `drawLines` overloads are asynchronous.
  - `glGetUniformLocation` answers a negative int for an absent uniform, while
    WebGL answers `null`; each `loc < 0` check of the original is a `=== null`
    check here, raising the same error.

WebGL2 keeps `gl.lineWidth`, but the specification permits an implementation to
support only the value 1.0, and every browser engine in practice does exactly
that. The call is issued where Java issues it, and the thick path above is what
actually delivers a wide line. Java's `glPointSize` travels as the
`pointSizeLocal` uniform `WebGLShaderPreprocessor` injects, set where Java
calls `glPointSize`.
*/
export class WebGLLineRenderer {
    private static readonly VERTEX_SHADER_FILE = "lineVertexShader.glsl";
    private static readonly FRAGMENT_SHADER_FILE = "linePixelShader.glsl";
    private static readonly resources = new _WebGLContextCache<LineRendererResources>();

    private constructor() {}

    /**
    Compiles the line program ahead of the first frame, which Java does lazily
    inside `ensureInitialized`; see the drawing-buffer rule recorded for the
    WebGL example programs, which is why a frame must not be the first to ask.
    */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLLineRenderer.ensureInitialized(gl);
    }

    /**
    Draws the line and point primitives of a list (as the painters of
    `vsdk/toolkit/render` build them), each with its width (or size) and
    depth bias, in the order they were added; its other primitives are
    ignored. No other state is changed.
    */
    public static async drawLineList(
        gl: WebGL2RenderingContext,
        modelViewProjection: Matrix4x4d,
        lines: Gizmo3DDrawList,
    ): Promise<void> {
        for (const p of lines.getPrimitives()) {
            if (p.getKind() === Gizmo3DDrawList.Kind.LINES) {
                await WebGLLineRenderer.drawLines(
                    gl,
                    modelViewProjection,
                    p.buildPositions(),
                    p.buildRgbColors(),
                    p.getLineWidth(),
                    p.getDepthBias(),
                );
            } else if (p.getKind() === Gizmo3DDrawList.Kind.POINTS) {
                await WebGLLineRenderer.drawPoints(
                    gl,
                    modelViewProjection,
                    p.buildPositions(),
                    p.buildRgbColors(),
                    p.getPointSize(),
                    p.getDepthBias(),
                );
            }
        }
    }

    /**
    Draws a set of colored points.
    @param gl WebGL context
    @param modelViewProjection matrix that takes the points to clip space
    @param positions x, y, z of each point
    @param colors r, g, b of each point
    @param pointSize size, in pixels
    @param depthBiasNdc depth bias, in normalized device coordinates
    */
    public static async drawPoints(
        gl: WebGL2RenderingContext,
        modelViewProjection: Matrix4x4d,
        positions: Float32Array | null,
        colors: Float32Array | null,
        pointSize: number,
        depthBiasNdc: number,
    ): Promise<void> {
        if (positions === null || colors === null || positions.length === 0) {
            return;
        }
        if (positions.length !== colors.length) {
            throw new Error("positions/colors length mismatch");
        }
        await WebGLLineRenderer.drawPrimitives(
            gl,
            modelViewProjection,
            positions,
            colors,
            gl.POINTS,
            depthBiasNdc,
            pointSize,
        );
    }

    public static async drawLines(
        gl: WebGL2RenderingContext,
        modelViewProjection: Matrix4x4d,
        positions: Float32Array,
        colors: Float32Array,
        lineWidth: number,
        depthBiasNdc = 0.0,
    ): Promise<void> {
        if (positions.length === 0) {
            return;
        }
        if (positions.length !== colors.length) {
            throw new Error("positions/colors length mismatch");
        }
        if (lineWidth <= 1.0) {
            await WebGLLineRenderer.drawPrimitives(
                gl,
                modelViewProjection,
                positions,
                colors,
                gl.LINES,
                depthBiasNdc,
                lineWidth,
            );
            return;
        }

        const viewport = gl.getParameter(gl.VIEWPORT) as Int32Array;
        const thickLines = new ThickLineTessellator(
            modelViewProjection,
            positions,
            colors,
            lineWidth,
            viewport[2] ?? 1,
            viewport[3] ?? 1,
        );
        if (thickLines.getPositions().length === 0) {
            return;
        }

        await WebGLLineRenderer.drawPrimitives(
            gl,
            Matrix4x4d.identityMatrix(),
            thickLines.getPositions(),
            thickLines.getColors(),
            gl.TRIANGLES,
            depthBiasNdc,
            1.0,
        );
    }

    private static async drawPrimitives(
        gl: WebGL2RenderingContext,
        modelViewProjection: Matrix4x4d,
        positions: Float32Array,
        colors: Float32Array,
        primitiveType: number,
        depthBiasNdc: number,
        lineWidth: number,
    ): Promise<void> {
        if (positions.length === 0) {
            return;
        }

        const resources = await WebGLLineRenderer.ensureInitialized(gl);
        WebGLLineRenderer.disableTextureBindings(gl);

        gl.useProgram(resources.program);
        gl.uniformMatrix4fv(resources.mvpLocation, false, modelViewProjection.exportToFloatArrayColumnOrder());
        gl.uniform1f(resources.depthBiasLocation, depthBiasNdc);

        gl.bindVertexArray(resources.vertexArray);

        gl.bindBuffer(gl.ARRAY_BUFFER, resources.positionBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, positions, gl.STREAM_DRAW);
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);

        gl.bindBuffer(gl.ARRAY_BUFFER, resources.colorBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, colors, gl.STREAM_DRAW);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 0, 0);

        if (primitiveType === gl.LINES) {
            gl.lineWidth(lineWidth);
        } else if (primitiveType === gl.POINTS && resources.pointSizeLocation !== null) {
            gl.uniform1f(resources.pointSizeLocation, lineWidth);
        }
        gl.drawArrays(primitiveType, 0, positions.length / 3);

        gl.disableVertexAttribArray(0);
        gl.disableVertexAttribArray(1);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        gl.bindVertexArray(null);
        gl.useProgram(null);
    }

    public static release(gl: WebGL2RenderingContext): void {
        const resources = WebGLLineRenderer.resources.get(gl);
        if (resources === undefined) {
            return;
        }

        gl.deleteBuffer(resources.positionBuffer);
        gl.deleteBuffer(resources.colorBuffer);
        gl.deleteVertexArray(resources.vertexArray);
        gl.deleteProgram(resources.program);

        WebGLLineRenderer.resources.delete(gl);
    }

    private static async ensureInitialized(gl: WebGL2RenderingContext): Promise<LineRendererResources> {
        const existing = WebGLLineRenderer.resources.get(gl);
        if (existing !== undefined) {
            return existing;
        }

        const program = await WebGLShaderProgramUtil.createProgramFromFiles(
            gl,
            WebGLLineRenderer.VERTEX_SHADER_FILE,
            WebGLLineRenderer.FRAGMENT_SHADER_FILE,
        );

        const mvpLocation = gl.getUniformLocation(program, "modelViewProjectionLocal");
        if (mvpLocation === null) {
            throw new Error("Missing uniform modelViewProjectionLocal");
        }
        const depthBiasLocation = gl.getUniformLocation(program, "depthBiasNdc");
        if (depthBiasLocation === null) {
            throw new Error("Missing uniform depthBiasNdc");
        }

        const vertexArray = gl.createVertexArray();
        const positionBuffer = gl.createBuffer();
        const colorBuffer = gl.createBuffer();
        if (vertexArray === null || positionBuffer === null || colorBuffer === null) {
            throw new Error("Failed to create line renderer buffers");
        }

        const resources: LineRendererResources = {
            program,
            vertexArray,
            positionBuffer,
            colorBuffer,
            mvpLocation,
            depthBiasLocation,
            pointSizeLocation: gl.getUniformLocation(program, "pointSizeLocal"),
        };
        WebGLLineRenderer.resources.set(gl, resources);
        return resources;
    }

    private static disableTextureBindings(gl: WebGL2RenderingContext): void {
        gl.activeTexture(gl.TEXTURE1);
        gl.bindTexture(gl.TEXTURE_2D, null);
        gl.activeTexture(gl.TEXTURE0);
        gl.bindTexture(gl.TEXTURE_2D, null);
    }
}
