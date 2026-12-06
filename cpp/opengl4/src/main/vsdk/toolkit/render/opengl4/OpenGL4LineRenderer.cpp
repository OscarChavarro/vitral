#include "java/lang/String.h"
#include <cmath>
#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#ifdef __APPLE__
#include <OpenGL/gl3.h>
#else
#include <glad/gl.h>
#include <GL/gl.h>
#endif
#include "vsdk/toolkit/render/ThickLineTessellator.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

unsigned int OpenGL4LineRenderer::vao = 0;
unsigned int OpenGL4LineRenderer::positionVbo = 0;
unsigned int OpenGL4LineRenderer::colorVbo = 0;
unsigned int OpenGL4LineRenderer::program = 0;
bool OpenGL4LineRenderer::initialized = false;

java::String OpenGL4LineRenderer::readShaderFile(const java::String& filename)
{
    FILE* file = fopen(filename.c_str(), "r");
    if ( file != 0 ) {
        fseek(file, 0, SEEK_END);
        long fileSize = ftell(file);
        if ( fileSize > 0 ) {
            fseek(file, 0, SEEK_SET);
            char* buffer = new char[fileSize + 1];
            size_t readSize = fread(buffer, 1, fileSize, file);
            buffer[readSize] = '\0';
            fclose(file);
            java::String result(buffer);
            delete[] buffer;
            return result;
        }
        fclose(file);
    }

    const char* prefixes[] = { "../", "../../", "../../../", "../../../../", 0 };
    for ( int i = 0; prefixes[i] != 0; i++ ) {
        java::String altPath = java::String(prefixes[i]).concat(filename);
        file = fopen(altPath.c_str(), "r");
        if ( file != 0 ) {
            fseek(file, 0, SEEK_END);
            long fileSize = ftell(file);
            if ( fileSize > 0 ) {
                fseek(file, 0, SEEK_SET);
                char* buffer = new char[fileSize + 1];
                size_t readSize = fread(buffer, 1, fileSize, file);
                buffer[readSize] = '\0';
                fclose(file);
                java::String result(buffer);
                delete[] buffer;
                return result;
            }
            fclose(file);
        }
    }

    fprintf(stderr, "Error: Could not open shader file: %s\n", filename.c_str());
    return "";
}

unsigned int OpenGL4LineRenderer::compileShader(
    const java::String& source, unsigned int type)
{
    unsigned int shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, 0);
    glCompileShader(shader);

    int success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if ( !success ) {
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool OpenGL4LineRenderer::initializeIfNeeded()
{
    if ( initialized ) {
        return true;
    }

    java::String vertexSource =
        readShaderFile("../etc/glslShaders/lineVertexShader.glsl");
    java::String fragmentSource =
        readShaderFile("../etc/glslShaders/linePixelShader.glsl");
    if ( vertexSource.isEmpty() || fragmentSource.isEmpty() ) {
        return false;
    }

    unsigned int vertexShader = compileShader(vertexSource, GL_VERTEX_SHADER);
    unsigned int fragmentShader = compileShader(fragmentSource, GL_FRAGMENT_SHADER);
    if ( vertexShader == 0 || fragmentShader == 0 ) {
        if ( vertexShader != 0 ) glDeleteShader(vertexShader);
        if ( fragmentShader != 0 ) glDeleteShader(fragmentShader);
        return false;
    }

    program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if ( !success ) {
        glDeleteProgram(program);
        program = 0;
        return false;
    }

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &positionVbo);
    glGenBuffers(1, &colorVbo);
    initialized = true;
    return true;
}

void OpenGL4LineRenderer::drawLineList(
    const Matrix4x4d& modelViewProjection,
    const Gizmo3DDrawList& lines)
{
    for ( long i = 0; i < lines.getPrimitives().size(); i++ ) {
        const Gizmo3DDrawList::Primitive& p = lines.getPrimitives().get(i);
        if ( p.getKind() == Gizmo3DDrawList::Kind::LINES ) {
            drawLines(modelViewProjection, p.buildPositions(),
                p.buildRgbColors(), (float)p.getLineWidth(),
                (float)p.getDepthBias());
        }
        else if ( p.getKind() == Gizmo3DDrawList::Kind::POINTS ) {
            drawPoints(modelViewProjection, p.buildPositions(),
                p.buildRgbColors(), (float)p.getPointSize(),
                (float)p.getDepthBias());
        }
    }
}

void OpenGL4LineRenderer::drawPoints(
    const Matrix4x4d& modelViewProjection,
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& colors,
    float pointSize,
    float depthBiasNdc)
{
    if ( positions.size() == 0 || colors.size() == 0 ) {
        return;
    }
    if ( positions.size() != colors.size() ) {
        fprintf(stderr, "OpenGL4LineRenderer positions/colors length mismatch\n");
        return;
    }
    drawPrimitives(modelViewProjection, positions, colors, GL_POINTS,
        depthBiasNdc, pointSize);
}

void OpenGL4LineRenderer::drawLines(
    const Matrix4x4d& modelViewProjection,
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& colors,
    float lineWidth)
{
    drawLines(modelViewProjection, positions, colors, lineWidth, 0.0f);
}

void OpenGL4LineRenderer::drawLines(
    const Matrix4x4d& modelViewProjection,
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& colors,
    float lineWidth,
    float depthBiasNdc)
{
    if ( positions.size() == 0 || colors.size() == 0 ) {
        return;
    }
    if ( positions.size() != colors.size() ) {
        fprintf(stderr, "OpenGL4LineRenderer positions/colors length mismatch\n");
        return;
    }

    if ( lineWidth <= 1.0f ) {
        drawThinLines(modelViewProjection, positions, colors, lineWidth,
            depthBiasNdc);
        return;
    }

    int viewport[4] = { 0, 0, 1, 1 };
    glGetIntegerv(GL_VIEWPORT, viewport);
    ThickLineTessellator lines(modelViewProjection, positions, colors,
        lineWidth, viewport[2], viewport[3]);
    if ( lines.getPositions().size() == 0 ) {
        return;
    }

    drawPrimitives(Matrix4x4d::identityMatrix(), lines.getPositions(),
        lines.getColors(), GL_TRIANGLES, depthBiasNdc, 1.0f);
}

void OpenGL4LineRenderer::drawThinLines(
    const Matrix4x4d& modelViewProjection,
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& colors,
    float lineWidth,
    float depthBiasNdc)
{
    drawPrimitives(modelViewProjection, positions, colors, GL_LINES,
        depthBiasNdc, lineWidth);
}

void OpenGL4LineRenderer::drawPrimitives(
    const Matrix4x4d& modelViewProjection,
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& colors,
    unsigned int primitiveType,
    float depthBiasNdc,
    float lineWidth)
{
    if ( positions.size() == 0 || colors.size() == 0 ) {
        return;
    }
    if ( !initializeIfNeeded() ) {
        return;
    }

    float* mvpFloat = modelViewProjection.exportToFloatArrayColumnOrder();
    glUseProgram(program);

    GLint mvpLoc = glGetUniformLocation(program, "modelViewProjectionLocal");
    if ( mvpLoc >= 0 ) {
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, mvpFloat);
    }
    GLint depthBiasLoc = glGetUniformLocation(program, "depthBiasNdc");
    if ( depthBiasLoc >= 0 ) {
        glUniform1f(depthBiasLoc, depthBiasNdc);
    }

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, positionVbo);
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(float),
        ArrayListStorage::data(const_cast<java::ArrayList<float>&>(positions)), GL_STREAM_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, colorVbo);
    glBufferData(GL_ARRAY_BUFFER, colors.size() * sizeof(float),
        ArrayListStorage::data(const_cast<java::ArrayList<float>&>(colors)), GL_STREAM_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(1);

    if ( primitiveType == GL_LINES ) {
        glLineWidth(lineWidth);
    }
    else if ( primitiveType == GL_POINTS ) {
        glPointSize(lineWidth);
    }
    glDrawArrays(primitiveType, 0, (GLsizei)(positions.size() / 3));

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);
    delete[] mvpFloat;
}

void OpenGL4LineRenderer::release()
{
    if ( !initialized ) {
        return;
    }

    if ( positionVbo != 0 ) {
        glDeleteBuffers(1, &positionVbo);
        positionVbo = 0;
    }
    if ( colorVbo != 0 ) {
        glDeleteBuffers(1, &colorVbo);
        colorVbo = 0;
    }
    if ( vao != 0 ) {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
    if ( program != 0 ) {
        glDeleteProgram(program);
        program = 0;
    }
    initialized = false;
}
