#include <cstdio>

#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RendererConfigurationShaderSelector.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderProgramUtil.h"

java::ArrayList<java::String> OpenGL4RendererConfigurationShaderSelector::programKeys;
java::ArrayList<unsigned int> OpenGL4RendererConfigurationShaderSelector::programIds;

namespace {

void setInt(unsigned int programId, const char* name, int value)
{
    GLint location = glGetUniformLocation(programId, name);
    if ( location >= 0 ) {
        glUniform1i(location, value);
    }
}

}

GlslProgramComposition OpenGL4RendererConfigurationShaderSelector::compose(
    const char* vertexFile, const char* pixelFile, const RendererConfiguration* quality)
{
    GlslProgramComposition composition(vertexFile, pixelFile);
    IndirectIlluminationComposition indirect = IndirectIlluminationSelector::select(quality);
    for ( long int i = 0; i < indirect.size(); i++ ) {
        composition.addModule("indirectIllumination", indirect.get(i)->getName());
    }
    return composition;
}

unsigned int OpenGL4RendererConfigurationShaderSelector::obtainProgram(
    const GlslProgramComposition& composition)
{
    java::String key = composition.getKey();
    for ( long int i = 0; i < programKeys.size(); i++ ) {
        if ( programKeys.get(i).equals(key) ) {
            return programIds.get(i);
        }
    }
    unsigned int programId = OpenGL4ShaderProgramUtil::createProgram(composition);
    // A program that could not be built is kept too, so it is reported once
    programKeys.add(key);
    programIds.add(programId);
    return programId;
}

unsigned int OpenGL4RendererConfigurationShaderSelector::selectSurfaceShaderProgram(
    const RendererConfiguration* quality, bool hasTexture, bool hasNormalMap)
{
    const char* vertexFile = "gouraudTextureVertexShader.glsl";
    const char* pixelFile = "gouraudTexturePixelShader.glsl";
    int shadingType = quality != nullptr ?
        quality->getShadingType() : RendererConfiguration::SHADING_TYPE_NOLIGHT;
    bool texture = quality != nullptr ? quality->isTextureSet() && hasTexture : hasTexture;
    bool bumpMap = quality != nullptr && quality->isBumpMapSet() && hasNormalMap;

    if ( shadingType == RendererConfiguration::SHADING_TYPE_NOLIGHT ) {
        vertexFile = texture ? "constantTextureVertexShader.glsl" : "constantVertexShader.glsl";
        pixelFile = texture ? "constantTexturePixelShader.glsl" : "constantPixelShader.glsl";
    }
    else if ( shadingType == RendererConfiguration::SHADING_TYPE_FLAT ) {
        vertexFile = texture ? "flatTexturedVertexShader.glsl" : "flatVertexShader.glsl";
        pixelFile = texture ? "flatTexturedPixelShader.glsl" : "flatPixelShader.glsl";
    }
    else if ( shadingType == RendererConfiguration::SHADING_TYPE_PHONG ) {
        vertexFile = bumpMap ? "phongTextureBumpVertexShader.glsl" : "phongTextureVertexShader.glsl";
        pixelFile = bumpMap ? "phongTextureBumpPixelShader.glsl" : "phongTexturePixelShader.glsl";
    }
    else if ( shadingType == RendererConfiguration::SHADING_TYPE_COOK_TERRANCE ) {
        vertexFile = bumpMap ? "phongTextureBumpVertexShader.glsl" : "phongTextureVertexShader.glsl";
        pixelFile = bumpMap ? "cookTextureBumpPixelShader.glsl" : "cookTexturePixelShader.glsl";
    }
    return obtainProgram(compose(vertexFile, pixelFile, quality));
}

void OpenGL4RendererConfigurationShaderSelector::activateShader(
    unsigned int programId, const Matrix4x4d& modelViewProjection,
    const RendererConfiguration* quality,
    float diffuseR, float diffuseG, float diffuseB)
{
    glUseProgram(programId);

    GLint location = glGetUniformLocation(programId, "modelViewProjectionLocal");
    if ( location >= 0 ) {
        float* matrix = modelViewProjection.exportToFloatArrayColumnOrder();
        glUniformMatrix4fv(location, 1, GL_FALSE, matrix);
        delete[] matrix;
    }
    location = glGetUniformLocation(programId, "diffuseColor");
    if ( location >= 0 ) {
        glUniform3f(location, diffuseR, diffuseG, diffuseB);
    }
    setInt(programId, "withTexture",
           (quality != nullptr && quality->isTextureSet()) ? 1 : 0);
    setInt(programId, "withVertexColors",
           (quality != nullptr && quality->getUseVertexColors()) ? 1 : 0);
    setInt(programId, "sTexture", 0);
    setInt(programId, "sNormalMap", 1);
}

void OpenGL4RendererConfigurationShaderSelector::deactivateShader()
{
    glUseProgram(0);
}

void OpenGL4RendererConfigurationShaderSelector::dispose()
{
    for ( long int i = 0; i < programIds.size(); i++ ) {
        if ( programIds.get(i) != 0 ) {
            glDeleteProgram(programIds.get(i));
        }
    }
    programKeys.clear();
    programIds.clear();
}
