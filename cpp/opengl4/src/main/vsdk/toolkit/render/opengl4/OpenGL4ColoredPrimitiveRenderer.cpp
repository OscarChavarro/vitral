#include <cstdio>
#include <glad/gl.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ColoredPrimitiveRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderProgramUtil.h"

namespace {
const char* const VERTEX_SHADER_FILE = "coloredPrimitiveVertexShader.glsl";
const char* const FRAGMENT_SHADER_FILE = "coloredPrimitivePixelShader.glsl";
}

unsigned int OpenGL4ColoredPrimitiveRenderer::vao = 0;
unsigned int OpenGL4ColoredPrimitiveRenderer::positionVbo = 0;
unsigned int OpenGL4ColoredPrimitiveRenderer::colorVbo = 0;
unsigned int OpenGL4ColoredPrimitiveRenderer::program = 0;
int OpenGL4ColoredPrimitiveRenderer::mvpLocation = -1;
int OpenGL4ColoredPrimitiveRenderer::depthBiasLocation = -1;

bool OpenGL4ColoredPrimitiveRenderer::initializeIfNeeded()
{
    if ( program != 0 ) {
        return true;
    }
    program = OpenGL4ShaderProgramUtil::createProgramFromFiles(
        VERTEX_SHADER_FILE, FRAGMENT_SHADER_FILE);
    if ( program == 0 ) {
        return false;
    }
    mvpLocation = glGetUniformLocation(program, "modelViewProjectionLocal");
    depthBiasLocation = glGetUniformLocation(program, "depthBiasNdc");
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &positionVbo);
    glGenBuffers(1, &colorVbo);
    return true;
}

void OpenGL4ColoredPrimitiveRenderer::draw(
    const Matrix4x4d& mvp, unsigned int primitiveType,
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& colors)
{
    draw(mvp, primitiveType, positions, colors, 0.0f);
}

void OpenGL4ColoredPrimitiveRenderer::draw(
    const Matrix4x4d& mvp, unsigned int primitiveType,
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& colors, float depthBiasNdc)
{
    if ( positions.size() == 0 ) {
        return;
    }
    if ( positions.size() / 3 != colors.size() / 4 ) {
        fprintf(stderr,
            "OpenGL4ColoredPrimitiveRenderer positions/colors length mismatch\n");
        return;
    }
    if ( !initializeIfNeeded() ) {
        return;
    }
    float* matrix = mvp.exportToFloatArrayColumnOrder();
    glUseProgram(program);
    glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, matrix);
    glUniform1f(depthBiasLocation, depthBiasNdc);
    delete[] matrix;
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, positionVbo);
    glBufferData(GL_ARRAY_BUFFER, positions.size()*sizeof(float),
        ArrayListStorage::data(positions), GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glBindBuffer(GL_ARRAY_BUFFER, colorVbo);
    glBufferData(GL_ARRAY_BUFFER, colors.size()*sizeof(float),
        ArrayListStorage::data(colors), GL_STREAM_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, 0);
    glDrawArrays(primitiveType, 0, (GLsizei)(positions.size()/3));
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);
}

void OpenGL4ColoredPrimitiveRenderer::release()
{
    if ( positionVbo ) glDeleteBuffers(1, &positionVbo);
    if ( colorVbo ) glDeleteBuffers(1, &colorVbo);
    if ( vao ) glDeleteVertexArrays(1, &vao);
    if ( program ) glDeleteProgram(program);
    vao = positionVbo = colorVbo = program = 0;
}
