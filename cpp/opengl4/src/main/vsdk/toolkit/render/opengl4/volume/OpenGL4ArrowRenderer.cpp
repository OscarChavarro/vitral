#include "java/lang/String.h"
#include <cmath>
#include <cstdio>

#include <glad/gl.h>
#include <GL/gl.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshBuilder.h"
#include "vsdk/toolkit/render/opengl4/volume/OpenGL4ArrowRenderer.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

const int OpenGL4ArrowRenderer::SLICES = 16;
unsigned int OpenGL4ArrowRenderer::vao = 0;
unsigned int OpenGL4ArrowRenderer::vboPositions = 0;
unsigned int OpenGL4ArrowRenderer::vboNormals = 0;
unsigned int OpenGL4ArrowRenderer::vboUvs = 0;
unsigned int OpenGL4ArrowRenderer::program = 0;
int OpenGL4ArrowRenderer::vertexCount = 0;
bool OpenGL4ArrowRenderer::initialized = false;

void OpenGL4ArrowRenderer::draw(
    const Arrow* arrow,
    const Matrix4x4d& modelMatrix,
    const Matrix4x4d& projection,
    const Camera* camera,
    const java::ArrayList<Light*>& lights,
    const SimpleMaterial* material,
    const RendererConfiguration* quality)
{
    if ( arrow == 0 || camera == 0 || material == 0 || quality == 0 || lights.size() == 0 ) {
        return;
    }
    if ( !ensureProgram() || !ensureMesh(arrow) ) {
        return;
    }

    Matrix4x4d mvp = projection.multiply(modelMatrix);
    Matrix4x4d modelIt = modelMatrix.invert().transpose();

    glUseProgram(program);
    setMatrix(program, "modelViewProjectionLocal", mvp);
    setMatrix(program, "modelViewLocal", modelMatrix);
    setMatrix(program, "modelViewITLocal", modelIt);
    setVector3(program, "cameraPositionGlobal", camera->getPosition());

    int lightCount = 0;
    for ( long i = 0; i < lights.size(); i++ ) {
        Light* light = lights.get(i);
        if ( light == 0 ) {
            continue;
        }
        char name[64];
        std::snprintf(name, sizeof(name), "lightPositionsGlobal[%d]", lightCount);
        setVector3(program, name, light->getPosition());
        std::snprintf(name, sizeof(name), "lightColorsGlobal[%d]", lightCount);
        setVector3(program, name, light->getEmission());
        lightCount++;
    }

    setInt(program, "numberOfLights", lightCount);
    setVector3(program, "ambientColor", material->getAmbient());
    setVector3(program, "diffuseColor", material->getDiffuse());
    setVector3(program, "specularColor", material->getSpecular());
    setFloat(program, "phongExponent", (float)material->getPhongExponent());
    setInt(program, "withTexture", 0);
    setInt(program, "withBumpMap", 0);
    setInt(program, "withVertexColors", 0);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);

    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_CULL_FACE);
    glUseProgram(0);
}

void OpenGL4ArrowRenderer::dispose()
{
    if ( vboPositions != 0 ) { glDeleteBuffers(1, &vboPositions); vboPositions = 0; }
    if ( vboNormals != 0 ) { glDeleteBuffers(1, &vboNormals); vboNormals = 0; }
    if ( vboUvs != 0 ) { glDeleteBuffers(1, &vboUvs); vboUvs = 0; }
    if ( vao != 0 ) { glDeleteVertexArrays(1, &vao); vao = 0; }
    if ( program != 0 ) { glDeleteProgram(program); program = 0; }
    vertexCount = 0;
    initialized = false;
}

bool OpenGL4ArrowRenderer::ensureProgram()
{
    if ( program != 0 ) {
        return true;
    }
    program = buildProgram("gouraudTextureVertexShader.glsl", "gouraudTexturePixelShader.glsl");
    return program != 0;
}

bool OpenGL4ArrowRenderer::ensureMesh(const Arrow* arrow)
{
    if ( initialized ) {
        return true;
    }
    ArrowMesh mesh = buildArrowMesh(
        arrow->getBaseRadius(),
        arrow->getHeadRadius(),
        arrow->getBaseLength(),
        arrow->getHeadLength(),
        SLICES);
    uploadMesh(mesh);
    initialized = true;
    return true;
}

OpenGL4ArrowRenderer::ArrowMesh OpenGL4ArrowRenderer::buildArrowMesh(
    double baseRadius,
    double headRadius,
    double baseLength,
    double headLength,
    int slices)
{
    ArrowMesh mesh;

    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2.0 * java::Math::PI * i / slices;
        double a1 = 2.0 * java::Math::PI * (i + 1) / slices;
        float x0 = (float)(std::cos(a0) * baseRadius);
        float y0 = (float)(std::sin(a0) * baseRadius);
        float x1 = (float)(std::cos(a1) * baseRadius);
        float y1 = (float)(std::sin(a1) * baseRadius);
        float nx0 = (float)std::cos(a0);
        float ny0 = (float)std::sin(a0);
        float nx1 = (float)std::cos(a1);
        float ny1 = (float)std::sin(a1);

        addPos(mesh.positions, x0, y0, 0); addNorm(mesh.normals, nx0, ny0, 0); addUv(mesh.uvs, 0, 0);
        addPos(mesh.positions, x1, y1, 0); addNorm(mesh.normals, nx1, ny1, 0); addUv(mesh.uvs, 1, 0);
        addPos(mesh.positions, x1, y1, (float)baseLength); addNorm(mesh.normals, nx1, ny1, 0); addUv(mesh.uvs, 1, 1);

        addPos(mesh.positions, x0, y0, 0); addNorm(mesh.normals, nx0, ny0, 0); addUv(mesh.uvs, 0, 0);
        addPos(mesh.positions, x1, y1, (float)baseLength); addNorm(mesh.normals, nx1, ny1, 0); addUv(mesh.uvs, 1, 1);
        addPos(mesh.positions, x0, y0, (float)baseLength); addNorm(mesh.normals, nx0, ny0, 0); addUv(mesh.uvs, 0, 1);
    }

    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2.0 * java::Math::PI * i / slices;
        double a1 = 2.0 * java::Math::PI * (i + 1) / slices;
        float x0 = (float)(std::cos(a0) * baseRadius);
        float y0 = (float)(std::sin(a0) * baseRadius);
        float x1 = (float)(std::cos(a1) * baseRadius);
        float y1 = (float)(std::sin(a1) * baseRadius);

        addPos(mesh.positions, 0, 0, 0); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 0.5f, 0.5f);
        addPos(mesh.positions, x1, y1, 0); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 0, 0);
        addPos(mesh.positions, x0, y0, 0); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 1, 0);
    }

    float coneBase = (float)baseLength;
    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2.0 * java::Math::PI * i / slices;
        double a1 = 2.0 * java::Math::PI * (i + 1) / slices;
        float ox0 = (float)(std::cos(a0) * baseRadius);
        float oy0 = (float)(std::sin(a0) * baseRadius);
        float ox1 = (float)(std::cos(a1) * baseRadius);
        float oy1 = (float)(std::sin(a1) * baseRadius);
        float ix0 = (float)(std::cos(a0) * headRadius);
        float iy0 = (float)(std::sin(a0) * headRadius);
        float ix1 = (float)(std::cos(a1) * headRadius);
        float iy1 = (float)(std::sin(a1) * headRadius);

        addPos(mesh.positions, ox0, oy0, coneBase); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 0, 0);
        addPos(mesh.positions, ox1, oy1, coneBase); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 1, 0);
        addPos(mesh.positions, ix1, iy1, coneBase); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 1, 1);

        addPos(mesh.positions, ox0, oy0, coneBase); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 0, 0);
        addPos(mesh.positions, ix1, iy1, coneBase); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 1, 1);
        addPos(mesh.positions, ix0, iy0, coneBase); addNorm(mesh.normals, 0, 0, -1); addUv(mesh.uvs, 0, 1);
    }

    float apex = (float)(baseLength + headLength);
    float slantLength = (float)std::sqrt(headRadius * headRadius + headLength * headLength);
    float cosAlpha = slantLength > 1e-12f ? (float)(headLength / slantLength) : 1.0f;
    float sinAlpha = slantLength > 1e-12f ? (float)(headRadius / slantLength) : 0.0f;

    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2.0 * java::Math::PI * i / slices;
        double a1 = 2.0 * java::Math::PI * (i + 1) / slices;
        double aMid = (a0 + a1) * 0.5;
        float x0 = (float)(std::cos(a0) * headRadius);
        float y0 = (float)(std::sin(a0) * headRadius);
        float x1 = (float)(std::cos(a1) * headRadius);
        float y1 = (float)(std::sin(a1) * headRadius);
        float nx0 = (float)(std::cos(a0) * sinAlpha);
        float ny0 = (float)(std::sin(a0) * sinAlpha);
        float nx1 = (float)(std::cos(a1) * sinAlpha);
        float ny1 = (float)(std::sin(a1) * sinAlpha);
        float nxMid = (float)(std::cos(aMid) * sinAlpha);
        float nyMid = (float)(std::sin(aMid) * sinAlpha);

        addPos(mesh.positions, x0, y0, coneBase); addNorm(mesh.normals, nx0, ny0, cosAlpha); addUv(mesh.uvs, 0, 1);
        addPos(mesh.positions, x1, y1, coneBase); addNorm(mesh.normals, nx1, ny1, cosAlpha); addUv(mesh.uvs, 1, 1);
        addPos(mesh.positions, 0, 0, apex); addNorm(mesh.normals, nxMid, nyMid, cosAlpha); addUv(mesh.uvs, 0.5f, 0);
    }

    mesh.vertexCount = (int)(mesh.positions.size() / 3);
    return mesh;
}

void OpenGL4ArrowRenderer::uploadMesh(const ArrowMesh& mesh)
{
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vboPositions);
    glGenBuffers(1, &vboNormals);
    glGenBuffers(1, &vboUvs);

    glBindVertexArray(vao);
    uploadBuffer(vboPositions, 0, 3, mesh.positions);
    uploadBuffer(vboNormals, 1, 3, mesh.normals);
    uploadBuffer(vboUvs, 2, 2, mesh.uvs);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    vertexCount = mesh.vertexCount;
}

unsigned int OpenGL4ArrowRenderer::buildProgram(const char* vsFile, const char* fsFile)
{
    java::String vsSource = findShaderSource(vsFile);
    java::String fsSource = findShaderSource(fsFile);
    if ( vsSource.isEmpty() || fsSource.isEmpty() ) {
        std::fprintf(stderr, "OpenGL4ArrowRenderer shader not found: %s / %s\n", vsFile, fsFile);
        return 0;
    }

    unsigned int vs = compileShader(GL_VERTEX_SHADER, vsSource.c_str());
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fsSource.c_str());
    if ( vs == 0 || fs == 0 ) {
        if ( vs != 0 ) glDeleteShader(vs);
        if ( fs != 0 ) glDeleteShader(fs);
        return 0;
    }

    unsigned int linkedProgram = glCreateProgram();
    glAttachShader(linkedProgram, vs);
    glAttachShader(linkedProgram, fs);
    glLinkProgram(linkedProgram);
    glDeleteShader(vs);
    glDeleteShader(fs);

    int ok = 0;
    glGetProgramiv(linkedProgram, GL_LINK_STATUS, &ok);
    if ( !ok ) {
        char log[4096];
        glGetProgramInfoLog(linkedProgram, sizeof(log), 0, log);
        std::fprintf(stderr, "OpenGL4ArrowRenderer link error: %s\n", log);
        glDeleteProgram(linkedProgram);
        return 0;
    }
    return linkedProgram;
}

unsigned int OpenGL4ArrowRenderer::compileShader(unsigned int type, const char* source)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, 0);
    glCompileShader(shader);
    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if ( !ok ) {
        char log[4096];
        glGetShaderInfoLog(shader, sizeof(log), 0, log);
        std::fprintf(stderr, "OpenGL4ArrowRenderer shader compile error: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

java::String OpenGL4ArrowRenderer::readTextFile(const java::String& path)
{
    FILE* f = std::fopen(path.c_str(), "rb");
    if ( f == 0 ) return java::String();
    std::fseek(f, 0, SEEK_END);
    long size = std::ftell(f);
    if ( size <= 0 ) { std::fclose(f); return java::String(); }
    std::fseek(f, 0, SEEK_SET);
    char* buffer = new char[(size_t)size + 1u]();
    size_t readSize = std::fread(buffer, 1, (size_t)size, f);
    std::fclose(f);
    buffer[readSize] = '\0';
    java::String result(buffer);
    delete[] buffer;
    return result;
}

java::String OpenGL4ArrowRenderer::findShaderSource(const java::String& shaderFileName)
{
    const char* candidates[] = {
        "../../../../etc/glslShaders/",
        "../../../etc/glslShaders/",
        "../../etc/glslShaders/",
        "../etc/glslShaders/",
        "etc/glslShaders/"
    };
    for ( size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++ ) {
        java::String src = readTextFile(java::String(candidates[i]) + shaderFileName);
        if ( !src.isEmpty() ) return src;
    }
    return java::String();
}

void OpenGL4ArrowRenderer::addPos(java::ArrayList<float>& buf, float x, float y, float z)
{
    buf.add(x); buf.add(y); buf.add(z);
}

void OpenGL4ArrowRenderer::addNorm(java::ArrayList<float>& buf, float x, float y, float z)
{
    float len = std::sqrt(x * x + y * y + z * z);
    if ( len > 1e-12f ) {
        buf.add(x / len); buf.add(y / len); buf.add(z / len);
    }
    else {
        buf.add(0); buf.add(0); buf.add(1);
    }
}

void OpenGL4ArrowRenderer::addUv(java::ArrayList<float>& buf, float u, float v)
{
    buf.add(u); buf.add(v);
}

void OpenGL4ArrowRenderer::uploadBuffer(unsigned int bufferId, int attrib, int size, const java::ArrayList<float>& data)
{
    glBindBuffer(GL_ARRAY_BUFFER, bufferId);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(data.size() * sizeof(float)), ArrayListStorage::data(data), GL_STATIC_DRAW);
    glEnableVertexAttribArray((GLuint)attrib);
    glVertexAttribPointer((GLuint)attrib, size, GL_FLOAT, GL_FALSE, 0, 0);
}

void OpenGL4ArrowRenderer::setMatrix(unsigned int programId, const char* name, const Matrix4x4d& matrix)
{
    float* values = matrix.exportToFloatArrayColumnOrder();
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) glUniformMatrix4fv(loc, 1, GL_FALSE, values);
    delete[] values;
}

void OpenGL4ArrowRenderer::setVector3(unsigned int programId, const char* name, const Vector3Dd& value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) glUniform3f(loc, (float)value.x(), (float)value.y(), (float)value.z());
}

void OpenGL4ArrowRenderer::setVector3(unsigned int programId, const char* name, const ColorRgb& value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) glUniform3f(loc, (float)value.r(), (float)value.g(), (float)value.b());
}

void OpenGL4ArrowRenderer::setInt(unsigned int programId, const char* name, int value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) glUniform1i(loc, value);
}

void OpenGL4ArrowRenderer::setFloat(unsigned int programId, const char* name, float value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) glUniform1f(loc, value);
}

java::String OpenGL4ArrowRenderer::meshKey(const Arrow& arrow)
{
    char key[160];
    snprintf(key, sizeof(key), "arrow/%.17g/%.17g/%.17g/%.17g",
             arrow.getBaseLength(), arrow.getHeadLength(),
             arrow.getBaseRadius(), arrow.getHeadRadius());
    return key;
}

OpenGL4MeshRenderer::Mesh* OpenGL4ArrowRenderer::buildMesh(const Arrow& arrow)
{
    double h1 = arrow.getBaseLength();
    double h2 = arrow.getHeadLength();
    double r1 = arrow.getBaseRadius();
    double r2 = arrow.getHeadRadius();
    OpenGL4MeshBuilder builder(h1 + h2);

    builder.addFrustum(0, r1, h1, r1, MESH_SLICES);
    builder.addDisk(0, 0, r1, false, MESH_SLICES);
    builder.addFrustum(h1, r2, h1 + h2, 0, MESH_SLICES);
    builder.addDisk(h1, r1, r2, false, MESH_SLICES);
    return builder.build();
}
