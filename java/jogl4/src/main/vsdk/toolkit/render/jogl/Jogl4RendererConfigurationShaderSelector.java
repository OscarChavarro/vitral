package vsdk.toolkit.render.jogl;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.render.glsl.GlslProgramComposition;
import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;
import vsdk.toolkit.render.illumination.IndirectIlluminationSelector;

/**
Selects the GLSL program (from the files of `etc/glslShaders`) that presents
the shading type of a `RendererConfiguration`: constant (no light), flat,
Gouraud, Phong or Cook-Torrance, with texture and bump map variants, and
with the modules of its indirect illumination schemes in the
`indirectIllumination` slot. Each program is built the first time it is
needed, and kept by the key of its `GlslProgramComposition`: only the
combinations that are used are compiled.
*/
public class Jogl4RendererConfigurationShaderSelector extends Jogl4Renderer {
    // The programs built, by the keys of their compositions
    private static final ArrayList<String> programKeys = new ArrayList<>();
    private static final ArrayList<Integer> programIds = new ArrayList<>();

    /**
    @param gl the OpenGL 4 context
    @param quality configuration to present, or null for a constant color
    @return the constant program, textured when `quality` sets the texture
    */
    public static int selectShaderProgram(GL4 gl, RendererConfiguration quality)
    {
        if ( quality != null && quality.isTextureSet() ) {
            return obtainProgram(gl, compose(
                "constantTextureVertexShader.glsl", "constantTexturePixelShader.glsl", quality));
        }
        return obtainProgram(gl, compose("constantVertexShader.glsl", "constantPixelShader.glsl", quality));
    }

    /**
    @param gl the OpenGL 4 context
    @param quality configuration to present, or null for a constant color
    @param hasTexture true if a diffuse texture is available
    @param hasNormalMap true if a normal (bump) map is available
    @return the program
    */
    public static int selectSurfaceShaderProgram(
        GL4 gl,
        RendererConfiguration quality,
        boolean hasTexture,
        boolean hasNormalMap)
    {
        String vertexFile = "gouraudTextureVertexShader.glsl";
        String pixelFile = "gouraudTexturePixelShader.glsl";
        int shadingType = quality != null ?
            quality.getShadingType() : RendererConfiguration.SHADING_TYPE_NOLIGHT;
        boolean texture = quality != null ? quality.isTextureSet() && hasTexture : hasTexture;
        boolean bumpMap = quality != null && quality.isBumpMapSet() && hasNormalMap;

        if ( shadingType == RendererConfiguration.SHADING_TYPE_NOLIGHT ) {
            vertexFile = texture ? "constantTextureVertexShader.glsl" : "constantVertexShader.glsl";
            pixelFile = texture ? "constantTexturePixelShader.glsl" : "constantPixelShader.glsl";
        }
        else if ( shadingType == RendererConfiguration.SHADING_TYPE_FLAT ) {
            vertexFile = texture ? "flatTexturedVertexShader.glsl" : "flatVertexShader.glsl";
            pixelFile = texture ? "flatTexturedPixelShader.glsl" : "flatPixelShader.glsl";
        }
        else if ( shadingType == RendererConfiguration.SHADING_TYPE_PHONG ) {
            vertexFile = bumpMap ? "phongTextureBumpVertexShader.glsl" : "phongTextureVertexShader.glsl";
            pixelFile = bumpMap ? "phongTextureBumpPixelShader.glsl" : "phongTexturePixelShader.glsl";
        }
        else if ( shadingType == RendererConfiguration.SHADING_TYPE_COOK_TERRANCE ) {
            vertexFile = bumpMap ? "phongTextureBumpVertexShader.glsl" : "phongTextureVertexShader.glsl";
            pixelFile = bumpMap ? "cookTextureBumpPixelShader.glsl" : "cookTexturePixelShader.glsl";
        }
        return obtainProgram(gl, compose(vertexFile, pixelFile, quality));
    }

    /**
    @param vertexFile name of the vertex shader file
    @param pixelFile name of the fragment (pixel) shader file
    @param quality configuration to present, or null
    @return the composition of the two files with the modules of the
    indirect illumination schemes of `quality` (the constant ambient term
    when `quality` is null)
    */
    public static GlslProgramComposition compose(
        String vertexFile,
        String pixelFile,
        RendererConfiguration quality)
    {
        GlslProgramComposition composition = new GlslProgramComposition(vertexFile, pixelFile);
        IndirectIlluminationComposition indirect = IndirectIlluminationSelector.select(quality);
        for ( int i = 0; i < indirect.size(); i++ ) {
            composition.addModule("indirectIllumination", indirect.get(i).getName());
        }
        return composition;
    }

    /**
    @param gl the OpenGL 4 context
    @param composition the files and the modules of the program
    @return the program of `composition`, built the first time it is asked for
    @throws IllegalStateException when its shader files cannot be built
    */
    public static int obtainProgram(GL4 gl, GlslProgramComposition composition)
    {
        String key = composition.getKey();
        for ( int i = 0; i < programKeys.size(); i++ ) {
            if ( programKeys.get(i).equals(key) ) {
                return programIds.get(i);
            }
        }
        int programId = Jogl4ShaderProgramUtil.createProgram(gl, composition);
        programKeys.add(key);
        programIds.add(programId);
        return programId;
    }

    public static void activateShader(
        GL4 gl,
        int programId,
        Matrix4x4d modelViewProjection,
        RendererConfiguration quality,
        float diffuseR,
        float diffuseG,
        float diffuseB)
    {
        gl.glUseProgram(programId);

        int modelViewProjectionLoc = gl.glGetUniformLocation(programId, "modelViewProjectionLocal");
        if ( modelViewProjectionLoc >= 0 ) {
            gl.glUniformMatrix4fv(
                modelViewProjectionLoc,
                1,
                false,
                Jogl4MatrixRenderer.toColumnMajorFloatArray(modelViewProjection),
                0);
        }

        int diffuseColorLoc = gl.glGetUniformLocation(programId, "diffuseColor");
        if ( diffuseColorLoc >= 0 ) {
            gl.glUniform3f(diffuseColorLoc, diffuseR, diffuseG, diffuseB);
        }

        int withTextureLoc = gl.glGetUniformLocation(programId, "withTexture");
        if ( withTextureLoc >= 0 ) {
            int useTexture = (quality != null && quality.isTextureSet()) ? 1 : 0;
            gl.glUniform1i(withTextureLoc, useTexture);
        }

        int withVertexColorsLoc = gl.glGetUniformLocation(programId, "withVertexColors");
        if ( withVertexColorsLoc >= 0 ) {
            int useVertexColors = (quality != null && quality.getUseVertexColors()) ? 1 : 0;
            gl.glUniform1i(withVertexColorsLoc, useVertexColors);
        }

        int textureSamplerLoc = gl.glGetUniformLocation(programId, "sTexture");
        if ( textureSamplerLoc >= 0 ) {
            gl.glUniform1i(textureSamplerLoc, 0);
        }

        int normalSamplerLoc = gl.glGetUniformLocation(programId, "sNormalMap");
        if ( normalSamplerLoc >= 0 ) {
            gl.glUniform1i(normalSamplerLoc, 1);
        }
    }

    public static void deactivateShader(GL4 gl)
    {
        gl.glUseProgram(0);
    }

    /**
    Releases the programs. PRE: the context that built them is current.
    @param gl the OpenGL 4 context
    */
    public static void dispose(GL4 gl)
    {
        for ( int i = 0; i < programIds.size(); i++ ) {
            if ( programIds.get(i) != 0 ) {
                gl.glDeleteProgram(programIds.get(i));
            }
        }
        programKeys.clear();
        programIds.clear();
    }
}
