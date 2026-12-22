import {
    GlslProgramComposition,
    IndirectIlluminationSelector,
    RendererConfiguration,
    type IndirectIlluminationComposition,
    type Matrix4x4d,
} from "@vitral/base";
import { WebGLShaderProgramUtil } from "./WebGLShaderProgramUtil.js";
import { _WebGLContextCache } from "./_WebGLContextCache.js";

/**
The programs of one context, by the keys of their compositions: the ones
built, and the ones being built (or that could not be built)
*/
interface ProgramCache {
    readonly programs: Map<string, WebGLProgram>;
    readonly pending: Map<string, Promise<WebGLProgram>>;
}

/**
Port of `vsdk.toolkit.render.jogl.Jogl4RendererConfigurationShaderSelector`,
with the composition of C++'s `OpenGL4RendererConfigurationShaderSelector`.

Selects the GLSL program (from the files of `etc/glslShaders`) that presents
the shading type of a `RendererConfiguration`: constant (no light), flat,
Gouraud, Phong or Cook-Torrance, with texture and bump map variants, and
with the modules of its indirect illumination schemes in the
`indirectIllumination` slot. Each program is built the first time it is
needed, and kept by the key of its `GlslProgramComposition`: only the
combinations that are used are compiled. The files are the same ones the
Java GL4 pipeline uses.

Three runtime boundaries are crossed:

  - C++ keeps the programs in static lists, because an OpenGL application
    owns a single context for its whole life. A browser page can hold several
    independent `WebGL2RenderingContext` objects, and a program belongs to
    exactly one of them, so the programs are held per context, as the rest of
    `@vitral/webgl` already does.
  - A shader source arrives over `fetch`, so a program is built
    asynchronously; concurrent callers of the same composition share one
    build. A program that could not be built is kept too (its error is
    thrown again to every caller), so it is built once, as in C++.
  - `glGetUniformLocation` answers a negative int for an absent uniform, while
    WebGL answers `null`; every `loc >= 0` guard of the Java original is a
    `!== null` guard here.
*/
export class WebGLRendererConfigurationShaderSelector {
    private static readonly caches = new _WebGLContextCache<ProgramCache>();

    /**
    Java's `selectShaderProgram`: the constant program, textured when
    `quality` sets the texture
    */
    public static async selectShaderProgram(
        gl: WebGL2RenderingContext,
        quality: RendererConfiguration | null,
    ): Promise<WebGLProgram> {
        if (quality !== null && quality.isTextureSet()) {
            return WebGLRendererConfigurationShaderSelector.obtainProgram(
                gl,
                WebGLRendererConfigurationShaderSelector.compose(
                    "constantTextureVertexShader.glsl",
                    "constantTexturePixelShader.glsl",
                    quality,
                ),
            );
        }
        return WebGLRendererConfigurationShaderSelector.obtainProgram(
            gl,
            WebGLRendererConfigurationShaderSelector.compose(
                "constantVertexShader.glsl",
                "constantPixelShader.glsl",
                quality,
            ),
        );
    }

    /**
    @param quality configuration to present, or null for a constant color
    @param hasTexture true if a diffuse texture is available
    @param hasNormalMap true if a normal (bump) map is available
    @return the program
    */
    public static async selectSurfaceShaderProgram(
        gl: WebGL2RenderingContext,
        quality: RendererConfiguration | null,
        hasTexture: boolean,
        hasNormalMap: boolean,
    ): Promise<WebGLProgram> {
        let vertexFile = "gouraudTextureVertexShader.glsl";
        let pixelFile = "gouraudTexturePixelShader.glsl";
        const shadingType: number =
            quality !== null ? quality.getShadingType() : RendererConfiguration.SHADING_TYPE_NOLIGHT;
        const texture: boolean = quality !== null ? quality.isTextureSet() && hasTexture : hasTexture;
        const bumpMap: boolean = quality !== null && quality.isBumpMapSet() && hasNormalMap;

        if (shadingType === RendererConfiguration.SHADING_TYPE_NOLIGHT) {
            vertexFile = texture ? "constantTextureVertexShader.glsl" : "constantVertexShader.glsl";
            pixelFile = texture ? "constantTexturePixelShader.glsl" : "constantPixelShader.glsl";
        } else if (shadingType === RendererConfiguration.SHADING_TYPE_FLAT) {
            vertexFile = texture ? "flatTexturedVertexShader.glsl" : "flatVertexShader.glsl";
            pixelFile = texture ? "flatTexturedPixelShader.glsl" : "flatPixelShader.glsl";
        } else if (shadingType === RendererConfiguration.SHADING_TYPE_PHONG) {
            vertexFile = bumpMap ? "phongTextureBumpVertexShader.glsl" : "phongTextureVertexShader.glsl";
            pixelFile = bumpMap ? "phongTextureBumpPixelShader.glsl" : "phongTexturePixelShader.glsl";
        } else if (shadingType === RendererConfiguration.SHADING_TYPE_COOK_TERRANCE) {
            vertexFile = bumpMap ? "phongTextureBumpVertexShader.glsl" : "phongTextureVertexShader.glsl";
            pixelFile = bumpMap ? "cookTextureBumpPixelShader.glsl" : "cookTexturePixelShader.glsl";
        }
        return WebGLRendererConfigurationShaderSelector.obtainProgram(
            gl,
            WebGLRendererConfigurationShaderSelector.compose(vertexFile, pixelFile, quality),
        );
    }

    /**
    @return the composition of the two files with the modules of the
    indirect illumination schemes of `quality` (the constant ambient term
    when `quality` is null)
    */
    public static compose(
        vertexFile: string,
        pixelFile: string,
        quality: RendererConfiguration | null,
    ): GlslProgramComposition {
        const composition: GlslProgramComposition = new GlslProgramComposition(vertexFile, pixelFile);
        const indirect: IndirectIlluminationComposition = IndirectIlluminationSelector.select(quality);
        for (let i = 0; i < indirect.size(); i++) {
            composition.addModule("indirectIllumination", indirect.get(i).getName());
        }
        return composition;
    }

    /**
    @return the program of `composition`, built the first time it is asked
    for
    @throws Error if its shader files could not be built
    */
    public static async obtainProgram(
        gl: WebGL2RenderingContext,
        composition: GlslProgramComposition,
    ): Promise<WebGLProgram> {
        let cache: ProgramCache | undefined = WebGLRendererConfigurationShaderSelector.caches.get(gl);
        if (cache === undefined) {
            cache = { programs: new Map<string, WebGLProgram>(), pending: new Map<string, Promise<WebGLProgram>>() };
            WebGLRendererConfigurationShaderSelector.caches.set(gl, cache);
        }
        const key: string = composition.getKey();
        const existing: WebGLProgram | undefined = cache.programs.get(key);
        if (existing !== undefined) {
            return existing;
        }
        let pending: Promise<WebGLProgram> | undefined = cache.pending.get(key);
        if (pending === undefined) {
            pending = WebGLShaderProgramUtil.createProgram(gl, composition);
            cache.pending.set(key, pending);
        }
        const program: WebGLProgram = await pending;
        if (WebGLRendererConfigurationShaderSelector.caches.get(gl) !== cache) {
            // The programs were released while this one was being built
            gl.deleteProgram(program);
            return WebGLRendererConfigurationShaderSelector.obtainProgram(gl, composition);
        }
        cache.pending.delete(key);
        cache.programs.set(key, program);
        return program;
    }

    public static activateShader(
        gl: WebGL2RenderingContext,
        program: WebGLProgram,
        modelViewProjection: Matrix4x4d,
        quality: RendererConfiguration | null,
        diffuseR: number,
        diffuseG: number,
        diffuseB: number,
    ): void {
        gl.useProgram(program);

        const modelViewProjectionLoc = gl.getUniformLocation(program, "modelViewProjectionLocal");
        if (modelViewProjectionLoc !== null) {
            gl.uniformMatrix4fv(modelViewProjectionLoc, false, modelViewProjection.exportToFloatArrayColumnOrder());
        }

        const diffuseColorLoc = gl.getUniformLocation(program, "diffuseColor");
        if (diffuseColorLoc !== null) {
            gl.uniform3f(diffuseColorLoc, diffuseR, diffuseG, diffuseB);
        }

        const withTextureLoc = gl.getUniformLocation(program, "withTexture");
        if (withTextureLoc !== null) {
            const useTexture = quality !== null && quality.isTextureSet() ? 1 : 0;
            gl.uniform1i(withTextureLoc, useTexture);
        }

        const withVertexColorsLoc = gl.getUniformLocation(program, "withVertexColors");
        if (withVertexColorsLoc !== null) {
            const useVertexColors = quality !== null && quality.getUseVertexColors() ? 1 : 0;
            gl.uniform1i(withVertexColorsLoc, useVertexColors);
        }

        const textureSamplerLoc = gl.getUniformLocation(program, "sTexture");
        if (textureSamplerLoc !== null) {
            gl.uniform1i(textureSamplerLoc, 0);
        }

        const normalSamplerLoc = gl.getUniformLocation(program, "sNormalMap");
        if (normalSamplerLoc !== null) {
            gl.uniform1i(normalSamplerLoc, 1);
        }
    }

    public static deactivateShader(gl: WebGL2RenderingContext): void {
        gl.useProgram(null);
    }

    /**
    Releases the programs of `gl`. A program still being built is released
    when it is done.
    */
    public static dispose(gl: WebGL2RenderingContext): void {
        const cache = WebGLRendererConfigurationShaderSelector.caches.get(gl);
        if (cache === undefined) {
            return;
        }
        for (const program of cache.programs.values()) {
            gl.deleteProgram(program);
        }
        cache.programs.clear();
        cache.pending.clear();
        WebGLRendererConfigurationShaderSelector.caches.delete(gl);
    }
}
