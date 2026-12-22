import { ArrayList, GlslSourcePreprocessor, type GlslProgramComposition } from "@vitral/base";
import { WebGlslSourceReader } from "../glsl/WebGlslSourceReader.js";
import { WebGLShaderPreprocessor, type WebGLShaderKind } from "./WebGLShaderPreprocessor.js";

/**
A shader composed for WebGL2: its GLSL ES 3.00 text and the files it is made
of, by source string number (the names the `#line` directives refer to).
*/
export interface WebGLComposedShaderSource {
    readonly text: string;
    readonly sourceNames: readonly string[];
}

/**
Browser counterpart of `vsdk.toolkit.render.jogl.Jogl4ShaderLoader`.

Java searches the local file system for `etc/glslShaders/<name>`, walking up
from the working directory. A browser has no file system and no working
directory, so the same shader tree is served as a static asset and reached over
`fetch` (see `WebGlslSourceReader`). The GLSL sources themselves are the very
same files: the Vitral testsuite container publishes `etc/` verbatim.

A shader is composed in two steps. First the Vitral preprocessor
(`GlslSourcePreprocessor`) resolves its `#include` and `#slot` directives with
the modules of a `GlslProgramComposition`, as in every port; then
{@link WebGLShaderPreprocessor} adapts the OpenGL 4.1 core text to WebGL2
(GLSL ES 3.00), which is the only translation this runtime boundary needs.

Because `fetch` is asynchronous where `Files.readString` is not, every operation
that reaches a shader source is asynchronous in this port.
*/
export class WebGLShaderLoader {
    public static readonly SHADER_BASE_URL = "/etc/glslShaders";

    private static readonly reader = new WebGlslSourceReader(WebGLShaderLoader.SHADER_BASE_URL);

    private static readonly sources = new Map<string, Promise<WebGLComposedShaderSource>>();

    /**
    @param shaderFileName the shader, a path under the shader root
    @param shaderKind the stage the shader is adapted to
    @param composition the modules bound to the slots of the shader
    @return the composed shader, adapted to GLSL ES 3.00
    @throws Error when the shader cannot be composed (i.e. a file is missing)
    */
    public static async readShaderSource(
        shaderFileName: string,
        shaderKind: WebGLShaderKind,
        composition: GlslProgramComposition,
    ): Promise<WebGLComposedShaderSource> {
        const cacheKey = shaderKind + ":" + composition.getKey() + ":" + shaderFileName;
        const cached = WebGLShaderLoader.sources.get(cacheKey);
        if (cached !== undefined) {
            return cached;
        }

        const pending = WebGLShaderLoader.composeShaderSource(shaderFileName, shaderKind, composition);
        WebGLShaderLoader.sources.set(cacheKey, pending);
        try {
            return await pending;
        } catch (error) {
            WebGLShaderLoader.sources.delete(cacheKey);
            throw error;
        }
    }

    private static async composeShaderSource(
        shaderFileName: string,
        shaderKind: WebGLShaderKind,
        composition: GlslProgramComposition,
    ): Promise<WebGLComposedShaderSource> {
        const preprocessor: GlslSourcePreprocessor = new GlslSourcePreprocessor(WebGLShaderLoader.reader);
        const problem: string[] = [""];
        const sourceNames: ArrayList<string> = new ArrayList<string>();
        const source: string = await preprocessor.preprocess(shaderFileName, composition, problem, sourceNames);
        if (source.length === 0) {
            throw new Error(problem[0] + " (searched " + WebGLShaderLoader.SHADER_BASE_URL + ")");
        }
        const names: string[] = [];
        for (let i = 0; i < sourceNames.size(); i++) {
            names.push(sourceNames.get(i));
        }
        return { text: WebGLShaderPreprocessor.preprocess(source, shaderKind), sourceNames: names };
    }
}
