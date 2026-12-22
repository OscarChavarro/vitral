import {
    GlslProgramComposition,
    IndirectIlluminationModelUtil,
    IndirectIlluminationSelector,
    type IndirectIlluminationComposition,
} from "@vitral/base";
import { WebGLShaderLoader, type WebGLComposedShaderSource } from "./WebGLShaderLoader.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4ShaderProgramUtil`, with the
composition of C++'s `OpenGL4ShaderProgramUtil`: the shader files of
`etc/glslShaders` go through `GlslSourcePreprocessor` (their `#include` and
`#slot` directives) before they are compiled.

Two runtime boundaries are crossed here:

  - Shader sources are fetched, not read from disk, so
    `createProgramFromFiles` and `createProgram` are asynchronous. See
    {@link WebGLShaderLoader}.
  - Java calls `glBindFragDataLocation(program, 0, "fragColor")` before
    linking. WebGL2 has no such entry point; GLSL ES 3.00 requires the
    fragment output location to be declared in the shader text instead, which
    is what `WebGLShaderPreprocessor` leaves in place when it rewrites the
    OpenGL 4 `layout(location = 0) out` declaration. The resulting binding is
    the same single output at location 0.

Errors throw, as in Java (`IllegalStateException`), where C++ reports them on
the standard error and gives a 0 program. Java's `createProgramFromPaths` has
no counterpart: a path is a file-system concept, and the file flavor is
`createProgramFromFiles` above.
*/
export class WebGLShaderProgramUtil {
    /**
    Builds the program of the two files with the default modules: the
    constant ambient term in the `indirectIllumination` slot.
    @param vertexShaderFile name of the vertex shader file
    @param fragmentShaderFile name of the fragment (pixel) shader file
    @return the linked program
    */
    public static async createProgramFromFiles(
        gl: WebGL2RenderingContext,
        vertexShaderFile: string,
        fragmentShaderFile: string,
    ): Promise<WebGLProgram> {
        return WebGLShaderProgramUtil.createProgram(
            gl,
            WebGLShaderProgramUtil.defaultComposition(vertexShaderFile, fragmentShaderFile),
        );
    }

    /**
    Builds the program of `composition`.
    @return the linked program
    */
    public static async createProgram(
        gl: WebGL2RenderingContext,
        composition: GlslProgramComposition,
    ): Promise<WebGLProgram> {
        const vertexFile: string = composition.getVertexShaderFile();
        const pixelFile: string = composition.getFragmentShaderFile();
        const vertexSource: WebGLComposedShaderSource = await WebGLShaderLoader.readShaderSource(
            vertexFile,
            "vertex",
            composition,
        );
        const pixelSource: WebGLComposedShaderSource = await WebGLShaderLoader.readShaderSource(
            pixelFile,
            "fragment",
            composition,
        );

        const vertexShader: WebGLShader = WebGLShaderProgramUtil.compileComposedShader(
            gl,
            gl.VERTEX_SHADER,
            vertexSource,
            vertexFile,
        );
        let pixelShader: WebGLShader;
        try {
            pixelShader = WebGLShaderProgramUtil.compileComposedShader(gl, gl.FRAGMENT_SHADER, pixelSource, pixelFile);
        } catch (error) {
            gl.deleteShader(vertexShader);
            throw error;
        }
        return WebGLShaderProgramUtil.linkProgram(gl, vertexShader, pixelShader, composition.getKey() + ": ");
    }

    /**
    @return the composition of the two files with the default modules (see
    `createProgramFromFiles`)
    */
    public static defaultComposition(vertexShaderFile: string, fragmentShaderFile: string): GlslProgramComposition {
        const composition: GlslProgramComposition = new GlslProgramComposition(vertexShaderFile, fragmentShaderFile);
        const indirect: IndirectIlluminationComposition = IndirectIlluminationSelector.select(
            IndirectIlluminationModelUtil.DEFAULT_MODELS,
        );
        for (let i = 0; i < indirect.size(); i++) {
            composition.addModule("indirectIllumination", indirect.get(i).getName());
        }
        return composition;
    }

    /**
    Compiles a composed shader; the message of a compile error names the
    file and the table of its source strings
    */
    private static compileComposedShader(
        gl: WebGL2RenderingContext,
        shaderType: number,
        source: WebGLComposedShaderSource,
        fileName: string,
    ): WebGLShader {
        try {
            return WebGLShaderProgramUtil.compileShader(gl, shaderType, source.text);
        } catch (error) {
            let message: string = fileName + ": " + (error instanceof Error ? error.message : String(error));
            for (let i = 0; i < source.sourceNames.length; i++) {
                message += "\n    source " + i + ": " + source.sourceNames[i];
            }
            throw new Error(message);
        }
    }

    public static createProgramFromSources(
        gl: WebGL2RenderingContext,
        vertexSource: string,
        fragmentSource: string,
    ): WebGLProgram {
        const vertexShader = WebGLShaderProgramUtil.compileShader(gl, gl.VERTEX_SHADER, vertexSource);
        let fragmentShader: WebGLShader;
        try {
            fragmentShader = WebGLShaderProgramUtil.compileShader(gl, gl.FRAGMENT_SHADER, fragmentSource);
        } catch (error) {
            gl.deleteShader(vertexShader);
            throw error;
        }
        return WebGLShaderProgramUtil.linkProgram(gl, vertexShader, fragmentShader, "");
    }

    /**
    Links the two shaders into a program, and releases them
    @param context text that precedes the link log in the message of an error
    */
    private static linkProgram(
        gl: WebGL2RenderingContext,
        vertexShader: WebGLShader,
        fragmentShader: WebGLShader,
        context: string,
    ): WebGLProgram {
        const program = gl.createProgram();
        if (program === null) {
            gl.deleteShader(vertexShader);
            gl.deleteShader(fragmentShader);
            throw new Error("Failed to create shader program");
        }
        gl.attachShader(program, vertexShader);
        gl.attachShader(program, fragmentShader);
        gl.linkProgram(program);

        const linkStatus = gl.getProgramParameter(program, gl.LINK_STATUS) as boolean;
        if (!linkStatus) {
            const log = WebGLShaderProgramUtil.getProgramInfoLog(gl, program);
            gl.deleteShader(vertexShader);
            gl.deleteShader(fragmentShader);
            gl.deleteProgram(program);
            throw new Error("Program link error: " + context + log);
        }

        gl.detachShader(program, vertexShader);
        gl.detachShader(program, fragmentShader);
        gl.deleteShader(vertexShader);
        gl.deleteShader(fragmentShader);

        return program;
    }

    public static compileShader(gl: WebGL2RenderingContext, shaderType: number, source: string): WebGLShader {
        const shader = gl.createShader(shaderType);
        if (shader === null) {
            throw new Error("Failed to create shader");
        }
        gl.shaderSource(shader, source);
        gl.compileShader(shader);

        const compileStatus = gl.getShaderParameter(shader, gl.COMPILE_STATUS) as boolean;
        if (!compileStatus) {
            const log = WebGLShaderProgramUtil.getShaderInfoLog(gl, shader);
            gl.deleteShader(shader);
            throw new Error("Shader compile error: " + log);
        }

        return shader;
    }

    public static getShaderInfoLog(gl: WebGL2RenderingContext, shader: WebGLShader): string {
        const log = gl.getShaderInfoLog(shader);
        if (log === null || log.length <= 1) {
            return "(no log)";
        }
        return log;
    }

    public static getProgramInfoLog(gl: WebGL2RenderingContext, program: WebGLProgram): string {
        const log = gl.getProgramInfoLog(program);
        if (log === null || log.length <= 1) {
            return "(no log)";
        }
        return log;
    }
}
