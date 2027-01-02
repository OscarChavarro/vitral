import type { Camera } from "@vitral/base";
import { WebGLShaderProgramUtil } from "@vitral/webgl";
import { BuildingScene } from "./BuildingScene";
import type { RadiosityMesh } from "./RadiosityMesh";

interface RadiosityResources {
    readonly program: WebGLProgram;
    readonly vertexArray: WebGLVertexArrayObject;
    readonly buffers: readonly WebGLBuffer[];
}

/** Draws a `RadiosityMesh`, which stays in the GPU between frames: it has hundreds of thousands of points */
export class WebGLRadiosityRenderer {
    private static readonly VERTEX_SHADER = `#version 300 es
        uniform mat4 modelViewProjection;
        layout(location = 0) in vec3 position;
        layout(location = 1) in vec4 color;
        out vec3 light;
        out float height;
        void main() {
            light = color.rgb;
            height = position.z;
            gl_Position = modelViewProjection * vec4(position, 1.0);
        }`;
    private static readonly FRAGMENT_SHADER = `#version 300 es
        precision highp float;
        uniform float highest;
        in vec3 light;
        in float height;
        out vec4 fragment;
        void main() {
            if (height > highest) {
                discard;
            }
            fragment = vec4(light, 1.0);
        }`;
    private static readonly NO_CUT = 1.0e6;

    private context: WebGL2RenderingContext | null = null;
    private resources: RadiosityResources | null = null;
    private mesh: RadiosityMesh | null = null;

    /** PRE: the faces that are seen from behind are culled. @param isLow whether the walls are cut */
    public draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        mesh: RadiosityMesh,
        isCutaway: boolean,
        isLow: boolean,
    ): void {
        const { program, vertexArray } = this.prepare(gl, mesh);
        gl.useProgram(program);
        const projection = camera.calculateProjectionMatrix().exportToFloatArrayColumnOrder();
        gl.uniformMatrix4fv(gl.getUniformLocation(program, "modelViewProjection"), false, projection);
        const highest = gl.getUniformLocation(program, "highest");
        gl.bindVertexArray(vertexArray);
        const direction = camera.getFront();
        for (const { first, count, outward, isLoose } of mesh.getParts()) {
            if (!isCutaway || outward === null || outward.dotProduct(direction) > 0.0) {
                const isCut = isLow && !isLoose;
                gl.uniform1f(highest, isCut ? BuildingScene.CUT_HEIGHT : WebGLRadiosityRenderer.NO_CUT);
                gl.drawElements(gl.TRIANGLES, count, gl.UNSIGNED_INT, first * Uint32Array.BYTES_PER_ELEMENT);
            }
        }
        gl.bindVertexArray(null);
        gl.useProgram(null);
    }

    private prepare(gl: WebGL2RenderingContext, mesh: RadiosityMesh): RadiosityResources {
        if (this.resources === null || this.context !== gl) {
            // The objects of other context ended with it
            this.context = gl;
            this.mesh = null;
            this.resources = {
                program: WebGLShaderProgramUtil.createProgramFromSources(
                    gl,
                    WebGLRadiosityRenderer.VERTEX_SHADER,
                    WebGLRadiosityRenderer.FRAGMENT_SHADER,
                ),
                vertexArray: gl.createVertexArray(),
                buffers: [gl.createBuffer(), gl.createBuffer(), gl.createBuffer()],
            };
        }
        if (this.mesh !== mesh) {
            this.mesh = mesh;
            const [positions, colors, indexes] = this.resources.buffers;
            gl.bindVertexArray(this.resources.vertexArray);
            gl.bindBuffer(gl.ARRAY_BUFFER, positions);
            gl.bufferData(gl.ARRAY_BUFFER, mesh.positions, gl.STATIC_DRAW);
            gl.enableVertexAttribArray(0);
            gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);
            gl.bindBuffer(gl.ARRAY_BUFFER, colors);
            gl.bufferData(gl.ARRAY_BUFFER, mesh.colors, gl.STATIC_DRAW);
            gl.enableVertexAttribArray(1);
            gl.vertexAttribPointer(1, 4, gl.UNSIGNED_BYTE, true, 0, 0);
            gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, indexes);
            gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, mesh.indexes, gl.STATIC_DRAW);
            gl.bindVertexArray(null);
            gl.bindBuffer(gl.ARRAY_BUFFER, null);
            gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, null);
        }
        return this.resources;
    }
}
