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
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderUniforms.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl4/volume/OpenGL4ArrowRenderer.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4IlluminationUniforms.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderProgramUtil.h"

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
    OpenGL4ShaderUniforms::setMatrix(program, "modelViewProjectionLocal", mvp);
    OpenGL4ShaderUniforms::setMatrix(program, "modelViewLocal", modelMatrix);
    OpenGL4ShaderUniforms::setMatrix(program, "modelViewITLocal", modelIt);
    OpenGL4ShaderUniforms::setVector3(program, "cameraPositionGlobal", camera->getPosition());

    OpenGL4IlluminationUniforms::setSceneLights(program, &lights);
    OpenGL4ShaderUniforms::setVector3(program, "ambientColor", material->getAmbient());
    OpenGL4ShaderUniforms::setVector3(program, "diffuseColor", material->getDiffuse());
    OpenGL4ShaderUniforms::setVector3(program, "specularColor", material->getSpecular());
    OpenGL4ShaderUniforms::setFloat(program, "phongExponent", (float)material->getPhongExponent());
    OpenGL4ShaderUniforms::setInt(program, "withTexture", 0);
    OpenGL4ShaderUniforms::setInt(program, "withBumpMap", 0);
    OpenGL4ShaderUniforms::setInt(program, "withVertexColors", 0);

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
    program = OpenGL4ShaderProgramUtil::createProgramFromFiles("gouraudTextureVertexShader.glsl",
        "gouraudTexturePixelShader.glsl");
    return program != 0;
}

bool OpenGL4ArrowRenderer::ensureMesh(const Arrow* arrow)
{
    if ( initialized ) {
        return true;
    }
    TriangleArrayBuilder::TriangleArrays* mesh =
        GeometryTessellator::tessellateArrow(arrow, SLICES, false);
    uploadMesh(*mesh);
    delete mesh;
    initialized = true;
    return true;
}

void OpenGL4ArrowRenderer::uploadMesh(
    const TriangleArrayBuilder::TriangleArrays& mesh)
{
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vboPositions);
    glGenBuffers(1, &vboNormals);
    glGenBuffers(1, &vboUvs);

    glBindVertexArray(vao);
    uploadBuffer(vboPositions, 0, 3, mesh.getPositions());
    uploadBuffer(vboNormals, 1, 3, mesh.getNormals());
    uploadBuffer(vboUvs, 2, 2, mesh.getUvs());
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    vertexCount = mesh.getVertexCount();
}

void OpenGL4ArrowRenderer::uploadBuffer(unsigned int bufferId, int attrib, int size, const java::ArrayList<float>& data)
{
    glBindBuffer(GL_ARRAY_BUFFER, bufferId);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(data.size() * sizeof(float)), ArrayListStorage::data(data), GL_STATIC_DRAW);
    glEnableVertexAttribArray((GLuint)attrib);
    glVertexAttribPointer((GLuint)attrib, size, GL_FLOAT, GL_FALSE, 0, 0);
}
