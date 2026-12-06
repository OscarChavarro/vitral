import { Camera, CameraVolumePainter, Gizmo3DDrawList, Matrix4x4d } from "@vitral/base";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

interface LineRendererResources {
    program: WebGLProgram;
    vertexArray: WebGLVertexArrayObject;
    positionBuffer: WebGLBuffer;
    colorBuffer: WebGLBuffer;
    mvpLocation: WebGLUniformLocation;
}

export class WebGLCameraRenderer {
    private static readonly resources = new _WebGLContextCache<LineRendererResources>();

    public static activate(_gl: WebGL2RenderingContext, camera: Camera): Matrix4x4d {
        return camera.calculateProjectionMatrix();
    }

    public static activateCenter(_gl: WebGL2RenderingContext, camera: Camera): Matrix4x4d {
        const centeredCamera = new Camera(camera);
        centeredCamera.setPosition(centeredCamera.getPosition().multiply(0));
        centeredCamera.setNearPlaneDistance(0.1);
        centeredCamera.setFarPlaneDistance(10.0);
        return centeredCamera.calculateProjectionMatrix();
    }

    public static draw(gl: WebGL2RenderingContext, camera: Camera, projection?: Matrix4x4d): void {
        const resolvedProjection = projection ?? camera.calculateProjectionMatrix();
        const model = camera.getRotation().withTranslation(camera.getPosition());
        const modelViewProjection = resolvedProjection.multiply(model);
        WebGLCameraRenderer.drawVolume(gl, camera, modelViewProjection);
    }

    /**
    Draws the viewing volume of a camera (see `CameraVolumePainter`).
    */
    public static drawVolume(gl: WebGL2RenderingContext, camera: Camera, mvp: Matrix4x4d): void {
        const lines = new Gizmo3DDrawList();

        CameraVolumePainter.paint(lines, camera);
        WebGLCameraRenderer.drawLineList(gl, mvp, lines);
    }

    /**
    Draws the line primitives of a list (as the painters of
    `vsdk/toolkit/render` build them), each with its width, in the order
    they were added; its other primitives are ignored.
    */
    public static drawLineList(gl: WebGL2RenderingContext, mvp: Matrix4x4d, lines: Gizmo3DDrawList): void {
        for (const p of lines.getPrimitives()) {
            if (p.getKind() === Gizmo3DDrawList.Kind.LINES) {
                WebGLCameraRenderer.drawLines(gl, mvp, p.buildPositions(), p.buildRgbColors(), p.getLineWidth());
            }
        }
    }

    public static drawLines(
        gl: WebGL2RenderingContext,
        mvp: Matrix4x4d,
        positions: Float32Array,
        colors: Float32Array,
        lineWidth = 1.0,
    ): void {
        const resources = WebGLCameraRenderer.getResources(gl);
        gl.useProgram(resources.program);
        gl.bindVertexArray(resources.vertexArray);
        gl.uniformMatrix4fv(resources.mvpLocation, false, mvp.exportToFloatArrayColumnOrder());
        gl.bindBuffer(gl.ARRAY_BUFFER, resources.positionBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, positions, gl.STREAM_DRAW);
        gl.bindBuffer(gl.ARRAY_BUFFER, resources.colorBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, colors, gl.STREAM_DRAW);
        gl.lineWidth(lineWidth);
        gl.drawArrays(gl.LINES, 0, positions.length / 3);
        gl.bindVertexArray(null);
        gl.useProgram(null);
    }

    public static dispose(gl: WebGL2RenderingContext): void {
        const resources = WebGLCameraRenderer.resources.get(gl);
        if (!resources) return;
        gl.deleteBuffer(resources.positionBuffer);
        gl.deleteBuffer(resources.colorBuffer);
        gl.deleteVertexArray(resources.vertexArray);
        gl.deleteProgram(resources.program);
        WebGLCameraRenderer.resources.delete(gl);
    }

    private static getResources(gl: WebGL2RenderingContext): LineRendererResources {
        const existing = WebGLCameraRenderer.resources.get(gl);
        if (existing) return existing;

        const program = WebGLCameraRenderer.createProgram(gl);
        const vertexArray = gl.createVertexArray();
        const positionBuffer = gl.createBuffer();
        const colorBuffer = gl.createBuffer();
        const mvpLocation = gl.getUniformLocation(program, "modelViewProjectionLocal");
        if (!vertexArray || !positionBuffer || !colorBuffer || !mvpLocation) {
            throw new Error("Failed to create WebGL camera renderer resources.");
        }

        gl.bindVertexArray(vertexArray);
        gl.bindBuffer(gl.ARRAY_BUFFER, positionBuffer);
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);
        gl.bindBuffer(gl.ARRAY_BUFFER, colorBuffer);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 0, 0);
        gl.bindVertexArray(null);

        const resources = { program, vertexArray, positionBuffer, colorBuffer, mvpLocation };
        WebGLCameraRenderer.resources.set(gl, resources);
        return resources;
    }

    private static createProgram(gl: WebGL2RenderingContext): WebGLProgram {
        const vertexShader = WebGLCameraRenderer.compileShader(
            gl,
            gl.VERTEX_SHADER,
            `#version 300 es
uniform mat4 modelViewProjectionLocal;
layout(location = 0) in vec3 PObject;
layout(location = 1) in vec3 emissionColor;
out vec3 vertexColor;
void main() {
    vertexColor = emissionColor;
    gl_Position = modelViewProjectionLocal * vec4(PObject, 1.0);
}`,
        );
        const fragmentShader = WebGLCameraRenderer.compileShader(
            gl,
            gl.FRAGMENT_SHADER,
            `#version 300 es
precision highp float;
in vec3 vertexColor;
out vec4 fragColor;
void main() {
    fragColor = vec4(vertexColor, 1.0);
}`,
        );
        const program = gl.createProgram();
        if (!program) throw new Error("Failed to create WebGL camera renderer shader program.");
        gl.attachShader(program, vertexShader);
        gl.attachShader(program, fragmentShader);
        gl.linkProgram(program);
        gl.deleteShader(vertexShader);
        gl.deleteShader(fragmentShader);
        if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
            const log = gl.getProgramInfoLog(program) ?? "(no log)";
            gl.deleteProgram(program);
            throw new Error(`WebGL camera renderer program link error: ${log}`);
        }
        return program;
    }

    private static compileShader(gl: WebGL2RenderingContext, shaderType: number, source: string): WebGLShader {
        const shader = gl.createShader(shaderType);
        if (!shader) throw new Error("Failed to create WebGL camera renderer shader.");
        gl.shaderSource(shader, source);
        gl.compileShader(shader);
        if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) {
            const log = gl.getShaderInfoLog(shader) ?? "(no log)";
            gl.deleteShader(shader);
            throw new Error(`WebGL camera renderer shader compile error: ${log}`);
        }
        return shader;
    }
}
