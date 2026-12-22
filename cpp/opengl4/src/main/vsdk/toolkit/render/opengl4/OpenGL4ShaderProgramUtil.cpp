#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include <cstdio>

#include <glad/gl.h>

#include "vsdk/toolkit/render/glsl/GlslFolderSourceReader.h"
#include "vsdk/toolkit/render/glsl/GlslProgramComposition.h"
#include "vsdk/toolkit/render/glsl/GlslSourcePreprocessor.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderProgramUtil.h"

namespace {

/**
@return the composed source of `fileName`, or an empty string (the problem
is reported)
*/
java::String composeSource(const java::String& fileName, const GlslProgramComposition& composition,
    java::ArrayList<java::String>* outSourceNames)
{
    GlslFolderSourceReader reader;
    GlslSourcePreprocessor preprocessor(reader);
    java::String problem;
    java::String source = preprocessor.preprocess(fileName, composition, &problem, outSourceNames);
    if ( source.isEmpty() ) {
        fprintf(stderr, "OpenGL4ShaderProgramUtil: %s\n", problem.c_str());
    }
    return source;
}

void reportSourceNames(const java::ArrayList<java::String>& sourceNames)
{
    for ( long int i = 0; i < sourceNames.size(); i++ ) {
        fprintf(stderr, "    source %ld: %s\n", i, sourceNames.get(i).c_str());
    }
}

GLuint compileShader(GLenum type, const java::String& source, const java::String& fileName,
    const java::ArrayList<java::String>& sourceNames)
{
    GLuint shader = glCreateShader(type);
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if ( !ok ) {
        char log[4096];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        fprintf(stderr, "OpenGL4ShaderProgramUtil: %s: %s\n", fileName.c_str(), log);
        reportSourceNames(sourceNames);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

}

GlslProgramComposition OpenGL4ShaderProgramUtil::defaultComposition(const char* vertexFile, const char* pixelFile)
{
    GlslProgramComposition composition(vertexFile, pixelFile);
    IndirectIlluminationComposition indirect =
        IndirectIlluminationSelector::select(IndirectIlluminationModelUtil::DEFAULT_MODELS);
    for ( long int i = 0; i < indirect.size(); i++ ) {
        composition.addModule("indirectIllumination", indirect.get(i)->getName());
    }
    return composition;
}

unsigned int OpenGL4ShaderProgramUtil::createProgramFromFiles(
    const char* vertexFile, const char* pixelFile)
{
    return createProgram(defaultComposition(vertexFile, pixelFile));
}

unsigned int OpenGL4ShaderProgramUtil::createProgram(const GlslProgramComposition& composition)
{
    const java::String& vertexFile = composition.getVertexShaderFile();
    const java::String& pixelFile = composition.getFragmentShaderFile();
    java::ArrayList<java::String> vertexSourceNames;
    java::ArrayList<java::String> pixelSourceNames;
    java::String vertexSource = composeSource(vertexFile, composition, &vertexSourceNames);
    java::String pixelSource = composeSource(pixelFile, composition, &pixelSourceNames);
    if ( vertexSource.isEmpty() || pixelSource.isEmpty() ) {
        return 0;
    }
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource, vertexFile, vertexSourceNames);
    GLuint pixelShader = compileShader(GL_FRAGMENT_SHADER, pixelSource, pixelFile, pixelSourceNames);
    if ( vertexShader == 0 || pixelShader == 0 ) {
        if ( vertexShader != 0 ) glDeleteShader(vertexShader);
        if ( pixelShader != 0 ) glDeleteShader(pixelShader);
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, pixelShader);
    glLinkProgram(program);
    glDeleteShader(vertexShader);
    glDeleteShader(pixelShader);

    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if ( !ok ) {
        char log[4096];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        fprintf(stderr, "OpenGL4ShaderProgramUtil: link %s: %s\n", composition.getKey().c_str(), log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}
