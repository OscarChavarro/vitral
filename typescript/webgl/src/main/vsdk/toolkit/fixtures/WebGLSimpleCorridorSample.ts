import { Gizmo3DDrawList, Matrix4x4d, SimpleCorridorSample } from "@vitral/base";
import { WebGLShaderPreprocessor } from "../render/webgl/WebGLShaderPreprocessor.js";
import { _webGLContextGeneration } from "../render/webgl/_WebGLContextCache.js";

const SHADER_BASE_URL = "/etc/glslShaders";

/**
Port of `vsdk.toolkit.fixtures.Jogl4SimpleCorridorSample`.

Draws the `SimpleCorridorSample` of `base` with the WebGL2 pipeline, from one
vertex buffer of its triangles and their colors.
*/
export class WebGLSimpleCorridorSample {
    private readonly corridor = new SimpleCorridorSample();

    private initialized = false;
    /** Context generation of the GL objects below (see `_WebGLContextCache`). */
    private generation = -1;
    private shaderProgram: WebGLProgram | null = null;
    private vertexArray: WebGLVertexArrayObject | null = null;
    private positionBuffer: WebGLBuffer | null = null;
    private colorBuffer: WebGLBuffer | null = null;
    private modelViewProjectionLocalLoc: WebGLUniformLocation | null = null;
    private withTextureLoc: WebGLUniformLocation | null = null;
    private withVertexColorsLoc: WebGLUniformLocation | null = null;
    private diffuseColorLoc: WebGLUniformLocation | null = null;
    private vertexCount = 0;

    /**
    Builds this fixture's geometry and shader program without drawing.

    Java has no counterpart: `Jogl4SimpleCorridorSample.drawGL` compiles on
    first use, and reading a GLSL file there is synchronous. Here a shader
    source arrives over `fetch`, so a first frame that compiled on demand would
    span a browser task boundary, and a WebGL drawing buffer is presented and
    cleared at such a boundary unless `preserveDrawingBuffer` is set: whatever
    was drawn before the boundary would be lost. Callers therefore prepare
    their resources once, which is what a JOGL program does in
    `init(GLAutoDrawable)`, and only then draw frames that never await a
    network read.
    */
    public async prepare(gl: WebGL2RenderingContext): Promise<void> {
        this.forgetIfRestored(gl);
        if (!this.initialized) {
            await this.initialize(gl);
        }
    }

    public async drawGL(gl: WebGL2RenderingContext, modelViewProjection: Matrix4x4d): Promise<void> {
        this.forgetIfRestored(gl);
        if (!this.initialized) {
            await this.initialize(gl);
        }

        gl.enable(gl.CULL_FACE);
        gl.cullFace(gl.BACK);

        gl.useProgram(this.shaderProgram);
        gl.uniformMatrix4fv(
            this.modelViewProjectionLocalLoc,
            false,
            modelViewProjection.exportToFloatArrayColumnOrder(),
        );

        if (this.withTextureLoc) {
            gl.uniform1i(this.withTextureLoc, 0);
        }
        if (this.withVertexColorsLoc) {
            gl.uniform1i(this.withVertexColorsLoc, 1);
        }
        if (this.diffuseColorLoc) {
            gl.uniform3f(this.diffuseColorLoc, 1.0, 1.0, 1.0);
        }

        gl.bindVertexArray(this.vertexArray);
        gl.drawArrays(gl.TRIANGLES, 0, this.vertexCount);
        gl.bindVertexArray(null);
        gl.useProgram(null);
    }

    public dispose(gl: WebGL2RenderingContext): void {
        if (this.positionBuffer) {
            gl.deleteBuffer(this.positionBuffer);
            this.positionBuffer = null;
        }
        if (this.colorBuffer) {
            gl.deleteBuffer(this.colorBuffer);
            this.colorBuffer = null;
        }
        if (this.vertexArray) {
            gl.deleteVertexArray(this.vertexArray);
            this.vertexArray = null;
        }
        if (this.shaderProgram) {
            gl.deleteProgram(this.shaderProgram);
            this.shaderProgram = null;
        }

        this.initialized = false;
        this.vertexCount = 0;
        this.modelViewProjectionLocalLoc = null;
        this.withTextureLoc = null;
        this.withVertexColorsLoc = null;
        this.diffuseColorLoc = null;
    }

    /**
    A restored context has lost the objects of this sample: they are dropped
    (not deleted, as they belong to the lost context) so the next use creates
    them again, as JOGL's `init` does on a new context.
    */
    private forgetIfRestored(gl: WebGL2RenderingContext): void {
        const generation = _webGLContextGeneration(gl);
        if (this.generation === generation) return;
        this.generation = generation;
        this.initialized = false;
        this.shaderProgram = null;
        this.vertexArray = null;
        this.positionBuffer = null;
        this.colorBuffer = null;
    }

    private async initialize(gl: WebGL2RenderingContext): Promise<void> {
        const geometry = this.buildGeometry();
        const program = await this.createShaderProgram(gl);

        this.shaderProgram = program;
        this.modelViewProjectionLocalLoc = gl.getUniformLocation(program, "modelViewProjectionLocal");
        if (!this.modelViewProjectionLocalLoc) {
            throw new Error("Missing modelViewProjectionLocal uniform");
        }
        this.withTextureLoc = gl.getUniformLocation(program, "withTexture");
        this.withVertexColorsLoc = gl.getUniformLocation(program, "withVertexColors");
        this.diffuseColorLoc = gl.getUniformLocation(program, "diffuseColor");

        this.vertexArray = gl.createVertexArray();
        this.positionBuffer = gl.createBuffer();
        this.colorBuffer = gl.createBuffer();
        if (!this.vertexArray || !this.positionBuffer || !this.colorBuffer) {
            throw new Error("Failed to create WebGL simple corridor resources.");
        }

        gl.bindVertexArray(this.vertexArray);

        gl.bindBuffer(gl.ARRAY_BUFFER, this.positionBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, geometry.positions, gl.STATIC_DRAW);
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);

        gl.bindBuffer(gl.ARRAY_BUFFER, this.colorBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, geometry.colors, gl.STATIC_DRAW);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 0, 0);

        gl.bindBuffer(gl.ARRAY_BUFFER, null);
        gl.bindVertexArray(null);

        this.vertexCount = geometry.positions.length / 3;
        this.initialized = true;
    }

    private async createShaderProgram(gl: WebGL2RenderingContext): Promise<WebGLProgram> {
        const [vertexSource, fragmentSource] = await Promise.all([
            this.readShaderSource("constantVertexShader.glsl", "vertex"),
            this.readShaderSource("constantPixelShader.glsl", "fragment"),
        ]);
        const vertexShader = this.compileShader(gl, gl.VERTEX_SHADER, vertexSource);
        const fragmentShader = this.compileShader(gl, gl.FRAGMENT_SHADER, fragmentSource);
        const program = gl.createProgram();
        if (!program) {
            throw new Error("Failed to create WebGL simple corridor shader program.");
        }

        gl.attachShader(program, vertexShader);
        gl.attachShader(program, fragmentShader);
        gl.linkProgram(program);
        gl.deleteShader(vertexShader);
        gl.deleteShader(fragmentShader);

        if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
            const log = gl.getProgramInfoLog(program) ?? "(no log)";
            gl.deleteProgram(program);
            throw new Error(`WebGL simple corridor program link error: ${log}`);
        }

        return program;
    }

    private compileShader(gl: WebGL2RenderingContext, shaderType: number, source: string): WebGLShader {
        const shader = gl.createShader(shaderType);
        if (!shader) {
            throw new Error("Failed to create WebGL simple corridor shader.");
        }
        gl.shaderSource(shader, source);
        gl.compileShader(shader);
        if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) {
            const log = gl.getShaderInfoLog(shader) ?? "(no log)";
            gl.deleteShader(shader);
            throw new Error(`WebGL simple corridor shader compile error: ${log}`);
        }
        return shader;
    }

    private async readShaderSource(shaderFileName: string, shaderKind: "vertex" | "fragment"): Promise<string> {
        const response = await fetch(`${SHADER_BASE_URL}/${shaderFileName}`);
        if (!response.ok) {
            throw new Error(`Shader not found: ${shaderFileName}`);
        }
        return WebGLShaderPreprocessor.preprocess(await response.text(), shaderKind);
    }

    /**
    @return the positions and the RGB colors of the triangles of the
    corridor (see `SimpleCorridorSample.paint`)
    */
    private buildGeometry(): { positions: Float32Array; colors: Float32Array } {
        const list = new Gizmo3DDrawList();
        let count = 0;

        this.corridor.paint(list);
        for (const p of list.getPrimitives()) {
            count += p.getNumberOfVertices();
        }
        const positions = new Float32Array(count * 3);
        const colors = new Float32Array(count * 3);
        let offset = 0;
        for (const p of list.getPrimitives()) {
            const pp = p.buildPositions();
            positions.set(pp, offset);
            colors.set(p.buildRgbColors(), offset);
            offset += pp.length;
        }
        return { positions, colors };
    }
}
