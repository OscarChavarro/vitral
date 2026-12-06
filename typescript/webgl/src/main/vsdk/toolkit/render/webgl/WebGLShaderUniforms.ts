import { ColorRgb, type Matrix4x4d, type Vector3Dd, type Vector4Dd } from "@vitral/base";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4ShaderUniforms`.

Setters of the uniform variables of the shader programs of the WebGL
renderers. A uniform that the program does not have (because the compiler
removed it, or the shader does not declare it) is ignored: WebGL answers
`null` for its location where OpenGL answers a negative number.

Java's two `setVector3` overloads (`Vector3Dd` and `ColorRgb`) are one
method here, that tells them apart by the class of the value.
*/
export class WebGLShaderUniforms {
    private constructor() {}

    public static setMatrix(gl: WebGL2RenderingContext, program: WebGLProgram, name: string, matrix: Matrix4x4d): void {
        const loc = gl.getUniformLocation(program, name);
        if (loc !== null) {
            gl.uniformMatrix4fv(loc, false, matrix.exportToFloatArrayColumnOrder());
        }
    }

    public static setVector3(
        gl: WebGL2RenderingContext,
        program: WebGLProgram,
        name: string,
        value: Vector3Dd | ColorRgb,
    ): void {
        const loc = gl.getUniformLocation(program, name);
        if (loc === null) {
            return;
        }
        if (value instanceof ColorRgb) {
            gl.uniform3f(loc, value.r(), value.g(), value.b());
        } else {
            gl.uniform3f(loc, value.x(), value.y(), value.z());
        }
    }

    public static setVector4(gl: WebGL2RenderingContext, program: WebGLProgram, name: string, value: Vector4Dd): void {
        const loc = gl.getUniformLocation(program, name);
        if (loc !== null) {
            gl.uniform4f(loc, value.x(), value.y(), value.z(), value.w());
        }
    }

    public static setInt(gl: WebGL2RenderingContext, program: WebGLProgram, name: string, value: number): void {
        const loc = gl.getUniformLocation(program, name);
        if (loc !== null) {
            gl.uniform1i(loc, value);
        }
    }

    public static setFloat(gl: WebGL2RenderingContext, program: WebGLProgram, name: string, value: number): void {
        const loc = gl.getUniformLocation(program, name);
        if (loc !== null) {
            gl.uniform1f(loc, value);
        }
    }
}
