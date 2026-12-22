#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/render/Md2FrameBuilder.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RendererConfigurationShaderSelector.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderUniforms.h"
#include "vsdk/toolkit/render/opengl4/surface/OpenGL4Md2MeshRenderer.h"

const float OpenGL4Md2MeshRenderer::SURFACE_POLYGON_OFFSET_FACTOR = 1.0f;
const float OpenGL4Md2MeshRenderer::SURFACE_POLYGON_OFFSET_UNITS = 1.0f;
const float OpenGL4Md2MeshRenderer::LINE_POLYGON_OFFSET_FACTOR = -1.0f;
const float OpenGL4Md2MeshRenderer::LINE_POLYGON_OFFSET_UNITS = -1.0f;

unsigned int OpenGL4Md2MeshRenderer::vaoId = 0;
unsigned int OpenGL4Md2MeshRenderer::positionVboId = 0;
unsigned int OpenGL4Md2MeshRenderer::normalVboId = 0;
unsigned int OpenGL4Md2MeshRenderer::uvVboId = 0;
int OpenGL4Md2MeshRenderer::vertexCount = 0;
int OpenGL4Md2MeshRenderer::textureId = 0;
Image* OpenGL4Md2MeshRenderer::textureOwner = nullptr;
bool OpenGL4Md2MeshRenderer::initialized = false;

void OpenGL4Md2MeshRenderer::initGL(Md2Mesh* /*md2Mesh*/)
{
    if ( initialized ) {
        return;
    }
    GLuint arrays[1];
    GLuint buffers[3];
    glGenVertexArrays(1, arrays);
    vaoId = arrays[0];
    glGenBuffers(3, buffers);
    positionVboId = buffers[0];
    normalVboId = buffers[1];
    uvVboId = buffers[2];
    initialized = true;
    textureId = 0;
    textureOwner = nullptr;
    vertexCount = 0;
}

void OpenGL4Md2MeshRenderer::draw(Md2Mesh* md2Mesh, Camera* camera,
    const Light* light, const RendererConfiguration* quality,
    double xTranslation)
{
    if ( md2Mesh == nullptr || camera == nullptr || light == nullptr ||
         quality == nullptr ) {
        return;
    }
    initGL(md2Mesh);

    Md2FrameBuilder::Frame* frame = Md2FrameBuilder::buildFrame(md2Mesh);
    if ( frame == nullptr || frame->getVertexCount() == 0 ) {
        delete frame;
        return;
    }
    uploadFrame(frame->getPositions(), frame->getNormals(), frame->getUvs());
    delete frame;

    textureId = updateTexture(md2Mesh);
    bool hasTexture = textureId > 0;
    bool useTexture = quality->isTextureSet() && hasTexture;

    Matrix4x4d model;
    model = model.translation(xTranslation, 0.0, 0.0);
    Matrix4x4d projection = camera->calculateProjectionMatrix();
    Matrix4x4d mvp = projection.multiply(model);
    Matrix4x4d modelIT = model.invert().transpose();

    SimpleMaterial material;
    material = material.withAmbient(ColorRgb(0.2, 0.2, 0.2));
    material = material.withDiffuse(ColorRgb(0.8, 0.8, 0.8));
    material = material.withSpecular(ColorRgb(1.0, 1.0, 1.0));
    material = material.withPhongExponent(32.0);

    if ( quality->isSurfacesSet() ) {
        unsigned int program = OpenGL4RendererConfigurationShaderSelector::
            selectSurfaceShaderProgram(quality, useTexture, false);
        configureProgram(program, mvp, model, modelIT, camera, light,
            material, quality, useTexture);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(SURFACE_POLYGON_OFFSET_FACTOR,
            SURFACE_POLYGON_OFFSET_UNITS);
        glDisable(GL_CULL_FACE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        render();
        glDisable(GL_POLYGON_OFFSET_FILL);
        OpenGL4RendererConfigurationShaderSelector::deactivateShader();
    }

    if ( quality->isWiresSet() ) {
        RendererConfiguration wireQuality;
        wireQuality.setTexture(false);
        wireQuality.setShadingType(RendererConfiguration::SHADING_TYPE_NOLIGHT);
        unsigned int program = OpenGL4RendererConfigurationShaderSelector::
            selectSurfaceShaderProgram(&wireQuality, false, false);
        SimpleMaterial wireMaterial(material);
        wireMaterial = wireMaterial.withAmbient(ColorRgb(0, 0, 0));
        wireMaterial = wireMaterial.withDiffuse(ColorRgb(1, 1, 1));
        wireMaterial = wireMaterial.withSpecular(ColorRgb(0, 0, 0));
        configureProgram(program, mvp, model, modelIT, camera, light,
            wireMaterial, &wireQuality, false);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(LINE_POLYGON_OFFSET_FACTOR, LINE_POLYGON_OFFSET_UNITS);
        glDisable(GL_CULL_FACE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glLineWidth(1.0f);
        render();
        glDisable(GL_POLYGON_OFFSET_LINE);
        OpenGL4RendererConfigurationShaderSelector::deactivateShader();
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    if ( quality->isPointsSet() ) {
        RendererConfiguration pointQuality;
        pointQuality.setTexture(false);
        pointQuality.setShadingType(
            RendererConfiguration::SHADING_TYPE_NOLIGHT);
        unsigned int program = OpenGL4RendererConfigurationShaderSelector::
            selectSurfaceShaderProgram(&pointQuality, false, false);
        SimpleMaterial pointMaterial(material);
        pointMaterial = pointMaterial.withAmbient(ColorRgb(0, 0, 0));
        pointMaterial = pointMaterial.withDiffuse(ColorRgb(1, 0, 0));
        pointMaterial = pointMaterial.withSpecular(ColorRgb(0, 0, 0));
        configureProgram(program, mvp, model, modelIT, camera, light,
            pointMaterial, &pointQuality, false);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glDisable(GL_CULL_FACE);
        glPointSize(4.0f);
        glBindVertexArray(vaoId);
        glDrawArrays(GL_POINTS, 0, vertexCount);
        glBindVertexArray(0);
        OpenGL4RendererConfigurationShaderSelector::deactivateShader();
    }

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void OpenGL4Md2MeshRenderer::dispose()
{
    if ( textureOwner != nullptr ) {
        OpenGL4ImageRenderer::unload(textureOwner);
        textureOwner = nullptr;
        textureId = 0;
    }
    GLuint ids[1];
    if ( positionVboId != 0 ) {
        ids[0] = positionVboId;
        glDeleteBuffers(1, ids);
        positionVboId = 0;
    }
    if ( normalVboId != 0 ) {
        ids[0] = normalVboId;
        glDeleteBuffers(1, ids);
        normalVboId = 0;
    }
    if ( uvVboId != 0 ) {
        ids[0] = uvVboId;
        glDeleteBuffers(1, ids);
        uvVboId = 0;
    }
    if ( vaoId != 0 ) {
        ids[0] = vaoId;
        glDeleteVertexArrays(1, ids);
        vaoId = 0;
    }
    vertexCount = 0;
    initialized = false;
}

void OpenGL4Md2MeshRenderer::configureProgram(unsigned int program,
    const Matrix4x4d& mvp, const Matrix4x4d& model,
    const Matrix4x4d& modelIT, Camera* camera, const Light* light,
    const SimpleMaterial& material, const RendererConfiguration* quality,
    bool withTexture)
{
    ColorRgb kd = material.getDiffuse();
    OpenGL4RendererConfigurationShaderSelector::activateShader(
        program,
        mvp,
        quality,
        (float)kd.r(),
        (float)kd.g(),
        (float)kd.b());

    OpenGL4ShaderUniforms::setMatrix(program, "modelViewLocal", model);
    OpenGL4ShaderUniforms::setMatrix(program, "modelViewITLocal", modelIT);
    OpenGL4ShaderUniforms::setVector3(program, "cameraPositionGlobal",
        camera->getPosition());
    OpenGL4ShaderUniforms::setVector3(program, "lightPositionsGlobal[0]",
        light->getPosition());
    OpenGL4ShaderUniforms::setVector3(program, "lightColorsGlobal[0]",
        light->getEmission());
    OpenGL4ShaderUniforms::setInt(program, "numberOfLights", 1);
    OpenGL4ShaderUniforms::setVector3(program, "ambientColor",
        material.getAmbient());
    OpenGL4ShaderUniforms::setVector3(program, "diffuseColor",
        material.getDiffuse());
    OpenGL4ShaderUniforms::setVector3(program, "specularColor",
        material.getSpecular());
    OpenGL4ShaderUniforms::setFloat(program, "phongExponent",
        (float)material.getPhongExponent());
    OpenGL4ShaderUniforms::setInt(program, "withTexture", withTexture ? 1 : 0);
    OpenGL4ShaderUniforms::setInt(program, "withBumpMap", 0);

    if ( withTexture ) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, (GLuint)textureId);
    }
}

int OpenGL4Md2MeshRenderer::updateTexture(Md2Mesh* md2Mesh)
{
    if ( md2Mesh->skins.isEmpty() || md2Mesh->skins.get(0) == nullptr ) {
        textureOwner = nullptr;
        textureId = 0;
        return 0;
    }
    Image* current = md2Mesh->skins.get(0);
    if ( current != textureOwner ) {
        textureOwner = current;
        textureId = OpenGL4ImageRenderer::activate(current);
    }
    return textureId;
}

void OpenGL4Md2MeshRenderer::uploadFrame(
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& normals, const java::ArrayList<float>& uvs)
{
    vertexCount = (int)(positions.size() / 3);
    glBindVertexArray(vaoId);

    glBindBuffer(GL_ARRAY_BUFFER, positionVboId);
    glBufferData(GL_ARRAY_BUFFER,
        (GLsizeiptr)(positions.size() * sizeof(float)),
        ArrayListStorage::data(positions), GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

    glBindBuffer(GL_ARRAY_BUFFER, normalVboId);
    glBufferData(GL_ARRAY_BUFFER,
        (GLsizeiptr)(normals.size() * sizeof(float)),
        ArrayListStorage::data(normals), GL_STREAM_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);

    glBindBuffer(GL_ARRAY_BUFFER, uvVboId);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(uvs.size() * sizeof(float)),
        ArrayListStorage::data(uvs), GL_STREAM_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void OpenGL4Md2MeshRenderer::render()
{
    glBindVertexArray(vaoId);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}
