import type { Matrix4x4d } from "@vitral/base";
import { WebGLShaderProgramUtil } from "./WebGLShaderProgramUtil.js";

/**
Draws large point clouds with a color (and transparency) per point and no
lighting, with the program of `WebGLColoredPrimitiveRenderer`.

Unlike `WebGLColoredPrimitiveRenderer`, which uploads its batch on every
call, this renderer keeps the positions in a static buffer that changes only
when `setPositions` is called, and the colors in a dynamic buffer that
`setColors` replaces (for example when the selection changes), so drawing a
cloud of hundreds of thousands of points again costs a single draw call. The
point size is the `pointSizeLocal` uniform the `WebGLShaderPreprocessor`
installs.

An instance belongs to one `WebGL2RenderingContext`; after a context loss,
create a new one. The caller sets the depth test and blending.
*/
export class WebGLPointCloudRenderer {
    private static readonly VERTEX_SHADER_FILE = "coloredPrimitiveVertexShader.glsl";
    private static readonly FRAGMENT_SHADER_FILE = "coloredPrimitivePixelShader.glsl";

    private pointCount = 0;
    private colorCount = 0;

    private constructor(
        private readonly gl: WebGL2RenderingContext,
        private readonly program: WebGLProgram,
        private readonly vertexArray: WebGLVertexArrayObject,
        private readonly positionBuffer: WebGLBuffer,
        private readonly colorBuffer: WebGLBuffer,
        private readonly mvpLocation: WebGLUniformLocation | null,
        private readonly depthBiasLocation: WebGLUniformLocation | null,
        private readonly pointSizeLocation: WebGLUniformLocation | null,
    ) {}

    /**
    Compiles the program and creates the buffers of a new point cloud.
    */
    public static async create(gl: WebGL2RenderingContext): Promise<WebGLPointCloudRenderer> {
        const program: WebGLProgram = await WebGLShaderProgramUtil.createProgramFromFiles(
            gl,
            WebGLPointCloudRenderer.VERTEX_SHADER_FILE,
            WebGLPointCloudRenderer.FRAGMENT_SHADER_FILE,
        );
        const vertexArray: WebGLVertexArrayObject | null = gl.createVertexArray();
        const positionBuffer: WebGLBuffer | null = gl.createBuffer();
        const colorBuffer: WebGLBuffer | null = gl.createBuffer();

        if (vertexArray === null || positionBuffer === null || colorBuffer === null) {
            throw new Error("WebGLPointCloudRenderer: cannot create its GL objects");
        }
        gl.bindVertexArray(vertexArray);
        gl.bindBuffer(gl.ARRAY_BUFFER, positionBuffer);
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);
        gl.bindBuffer(gl.ARRAY_BUFFER, colorBuffer);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 4, gl.FLOAT, false, 0, 0);
        gl.bindVertexArray(null);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        return new WebGLPointCloudRenderer(
            gl,
            program,
            vertexArray,
            positionBuffer,
            colorBuffer,
            gl.getUniformLocation(program, "modelViewProjectionLocal"),
            gl.getUniformLocation(program, "depthBiasNdc"),
            gl.getUniformLocation(program, "pointSizeLocal"),
        );
    }

    /**
    Replaces the points of the cloud.

    @param positions x, y, z of each point
    */
    public setPositions(positions: Float32Array): void {
        const gl = this.gl;
        gl.bindBuffer(gl.ARRAY_BUFFER, this.positionBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, positions, gl.STATIC_DRAW);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        this.pointCount = Math.floor(positions.length / 3);
    }

    /**
    Replaces the colors of the points.

    @param colors r, g, b, a of each point
    */
    public setColors(colors: Float32Array): void {
        const gl = this.gl;
        gl.bindBuffer(gl.ARRAY_BUFFER, this.colorBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, colors, gl.DYNAMIC_DRAW);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        this.colorCount = Math.floor(colors.length / 4);
    }

    public getPointCount(): number {
        return this.pointCount;
    }

    /**
    Draws the points that have both a position and a color.

    @param modelViewProjection matrix that takes the positions to clip space
    @param pointSize diameter of each point, in pixels
    @param depthBiasNdc depth bias, in normalized device coordinates
    */
    public draw(modelViewProjection: Matrix4x4d, pointSize: number, depthBiasNdc: number = 0.0): void {
        const count = Math.min(this.pointCount, this.colorCount);
        if (count === 0) {
            return;
        }
        const gl = this.gl;
        gl.useProgram(this.program);
        gl.uniformMatrix4fv(this.mvpLocation, false, modelViewProjection.exportToFloatArrayColumnOrder());
        gl.uniform1f(this.depthBiasLocation, depthBiasNdc);
        if (this.pointSizeLocation !== null) {
            gl.uniform1f(this.pointSizeLocation, pointSize);
        }
        gl.bindVertexArray(this.vertexArray);
        gl.drawArrays(gl.POINTS, 0, count);
        gl.bindVertexArray(null);
        gl.useProgram(null);
    }

    /**
    Releases the OpenGL objects. PRE: the context that created them is current.
    */
    public dispose(): void {
        const gl = this.gl;
        gl.deleteBuffer(this.positionBuffer);
        gl.deleteBuffer(this.colorBuffer);
        gl.deleteVertexArray(this.vertexArray);
        gl.deleteProgram(this.program);
        this.pointCount = 0;
        this.colorCount = 0;
    }
}
