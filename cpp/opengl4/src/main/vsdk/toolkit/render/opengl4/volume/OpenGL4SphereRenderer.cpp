#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include <cmath>
#include <cstdio>

#include <java/lang/Math.h>
#include "java/lang/String.h"
#include <glad/gl.h>
#include <GL/gl.h>
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4IlluminationUniforms.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RendererConfigurationShaderSelector.h"
#include "vsdk/toolkit/render/SpherePolyhedralCache.h"
#include "vsdk/toolkit/render/opengl4/volume/OpenGL4SphereRenderer.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
unsigned int OpenGL4SphereRenderer::vao = 0;
unsigned int OpenGL4SphereRenderer::vboPositions = 0;
unsigned int OpenGL4SphereRenderer::vboNormals = 0;
unsigned int OpenGL4SphereRenderer::vboUvs = 0;
unsigned int OpenGL4SphereRenderer::vboTangents = 0;
unsigned int OpenGL4SphereRenderer::vboBinormals = 0;

int OpenGL4SphereRenderer::cachedMeridians = -1;
int OpenGL4SphereRenderer::cachedParallels = -1;
unsigned int OpenGL4SphereRenderer::vertexCount = 0;

static const Vector3Dd DEFAULT_BUMP_SCALE(1.0, 1.0, 1.0);

bool OpenGL4SphereRenderer::initProgramIfNeeded()
{
    if (vao != 0) return true;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vboPositions);
    glGenBuffers(1, &vboNormals);
    glGenBuffers(1, &vboUvs);
    glGenBuffers(1, &vboTangents);
    glGenBuffers(1, &vboBinormals);
    return true;
}

bool OpenGL4SphereRenderer::buildSphereMeshIfNeeded(int meridians, int parallels)
{
    meridians = java::Math::max(12, meridians);
    parallels = java::Math::max(8, parallels);
    if (cachedMeridians == meridians && cachedParallels == parallels && vertexCount > 0) {
        return true;
    }

    // The tessellation comes from the sphere converted into a polyhedral
    // bounded solid (shared with the other drawing algorithms); a unit sphere
    // is uploaded once and scaled by the radius of each sphere drawn
    Sphere unitSphere(1.0);
    const SpherePolyhedralCache::Entry* entry =
        SpherePolyhedralCache::obtain(&unitSphere, meridians, parallels);
    if (entry == nullptr || entry->getVertexCount() <= 0) {
        return false;
    }
    const java::ArrayList<float>& positions = entry->getPositions();
    const java::ArrayList<float>& normals = entry->getNormals();
    const java::ArrayList<float>& uvs = entry->getUvs();
    const java::ArrayList<float>& tangents = entry->getTangents();
    const java::ArrayList<float>& binormals = entry->getBiNormals();

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vboPositions);
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(float), ArrayListStorage::data(positions), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, vboNormals);
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(float), ArrayListStorage::data(normals), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, vboUvs);
    glBufferData(GL_ARRAY_BUFFER, uvs.size() * sizeof(float), ArrayListStorage::data(uvs), GL_STATIC_DRAW);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, vboTangents);
    glBufferData(GL_ARRAY_BUFFER, tangents.size() * sizeof(float), ArrayListStorage::data(tangents), GL_STATIC_DRAW);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(3);

    glBindBuffer(GL_ARRAY_BUFFER, vboBinormals);
    glBufferData(GL_ARRAY_BUFFER, binormals.size() * sizeof(float), ArrayListStorage::data(binormals), GL_STATIC_DRAW);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(4);

    glBindVertexArray(0);

    cachedMeridians = meridians;
    cachedParallels = parallels;
    vertexCount = (unsigned int)entry->getVertexCount();
    return true;
}

void OpenGL4SphereRenderer::setUniform3f(unsigned int program, const char* name, const Vector3Dd& v)
{
    GLint loc = glGetUniformLocation(program, name);
    if (loc >= 0) glUniform3f(loc, (float)v.x(), (float)v.y(), (float)v.z());
}

void OpenGL4SphereRenderer::setUniform3f(unsigned int program, const char* name, const ColorRgb& c)
{
    GLint loc = glGetUniformLocation(program, name);
    if (loc >= 0) glUniform3f(loc, (float)c.r(), (float)c.g(), (float)c.b());
}

void OpenGL4SphereRenderer::setUniform1i(unsigned int program, const char* name, int v)
{
    GLint loc = glGetUniformLocation(program, name);
    if (loc >= 0) glUniform1i(loc, v);
}

void OpenGL4SphereRenderer::setUniform1f(unsigned int program, const char* name, float v)
{
    GLint loc = glGetUniformLocation(program, name);
    if (loc >= 0) glUniform1f(loc, v);
}

void OpenGL4SphereRenderer::configureMicrofacetUniforms(unsigned int programId, const SimpleMaterial* material)
{
    float roughness = 0.35f;
    float alpha = roughness * roughness;
    ColorRgb fresnelF0 = material->getSpecular();
    float kd = 1.0f;
    float ks = 1.0f;
    int fresnelModel = MicroFacetedMaterial::FRESNEL_MODEL_SCHLICK;
    int ndfModel = MicroFacetedMaterial::NDF_MODEL_BECKMANN;
    int geometryModel = MicroFacetedMaterial::GEOMETRY_MODEL_SMITH;
    ColorRgb eta(1.5, 1.5, 1.5);
    ColorRgb kappa(0.0, 0.0, 0.0);

    const MicroFacetedMaterial* mf = dynamic_cast<const MicroFacetedMaterial*>(material);
    if (mf) {
        roughness = (float)mf->getRoughness();
        alpha = (float)mf->getAlpha();
        fresnelF0 = mf->getFresnelF0();
        kd = (float)mf->getKd();
        ks = (float)mf->getKs();
        fresnelModel = mf->getFresnelModel();
        ndfModel = mf->getNdfModel();
        geometryModel = mf->getGeometryModel();
        eta = mf->getEta();
        kappa = mf->getKappa();
    }

    setUniform1f(programId, "cookRoughness", roughness);
    setUniform1f(programId, "cookAlpha", alpha);
    setUniform1f(programId, "cookKd", kd);
    setUniform1f(programId, "cookKs", ks);
    setUniform3f(programId, "cookF0", fresnelF0);
    setUniform3f(programId, "cookEta", eta);
    setUniform3f(programId, "cookKappa", kappa);
    setUniform1i(programId, "cookFresnelModel", fresnelModel);
    setUniform1i(programId, "cookNdfModel", ndfModel);
    setUniform1i(programId, "cookGeometryModel", geometryModel);
}

void OpenGL4SphereRenderer::draw(
    const Sphere* sphere,
    const Camera* camera,
    const java::ArrayList<Light*>* lights,
    const SimpleMaterial* material,
    const RendererConfiguration* quality,
    RGBImageUncompressed* textureMap,
    RGBImageUncompressed* bumpMapHeightRgb,
    const Matrix4x4d& modelRotation,
    int meridians,
    int parallels)
{
    if (sphere == nullptr || camera == nullptr || lights == nullptr || material == nullptr || quality == nullptr) {
        return;
    }
    if (!initProgramIfNeeded() || !buildSphereMeshIfNeeded(meridians, parallels)) {
        return;
    }

    bool hasTexture = (textureMap != nullptr);
    bool hasNormalMap = (bumpMapHeightRgb != nullptr);
    int textureId = hasTexture ? OpenGL4ImageRenderer::activate(textureMap) : 0;
    int normalMapId = (hasNormalMap && quality->isBumpMapSet()) ? OpenGL4ImageRenderer::activate(bumpMapHeightRgb) : 0;

    unsigned int programId = OpenGL4RendererConfigurationShaderSelector::selectSurfaceShaderProgram(
        quality, hasTexture, normalMapId > 0);
    if (programId == 0) return;

    Matrix4x4d localTransform = modelRotation.multiply(
        Matrix4x4d().scale(sphere->getRadius(), sphere->getRadius(), sphere->getRadius()));
    Matrix4x4d modelViewProjection = camera->calculateProjectionMatrix().multiply(localTransform);
    Matrix4x4d modelViewITLocal = localTransform.invert().transpose();

    float* mvpFloat = modelViewProjection.exportToFloatArrayColumnOrder();
    float* modelFloat = localTransform.exportToFloatArrayColumnOrder();
    float* modelItFloat = modelViewITLocal.exportToFloatArrayColumnOrder();

    glUseProgram(programId);

    GLint mvpLoc = glGetUniformLocation(programId, "modelViewProjectionLocal");
    if (mvpLoc >= 0) glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, mvpFloat);
    GLint modelLoc = glGetUniformLocation(programId, "modelViewLocal");
    if (modelLoc >= 0) glUniformMatrix4fv(modelLoc, 1, GL_FALSE, modelFloat);
    GLint modelItLoc = glGetUniformLocation(programId, "modelViewITLocal");
    if (modelItLoc >= 0) glUniformMatrix4fv(modelItLoc, 1, GL_FALSE, modelItFloat);

    setUniform3f(programId, "cameraPositionGlobal", camera->getPosition());
    OpenGL4IlluminationUniforms::setSceneLights(programId, lights);

    setUniform3f(programId, "ambientColor", material->getAmbient());
    setUniform3f(programId, "diffuseColor", material->getDiffuse());
    setUniform3f(programId, "specularColor", material->getSpecular());
    setUniform3f(programId, "bumpScale", DEFAULT_BUMP_SCALE);
    setUniform1f(programId, "phongExponent", (float)material->getPhongExponent());
    configureMicrofacetUniforms(programId, material);

    setUniform1i(programId, "withTexture", (quality->isTextureSet() && textureId > 0) ? 1 : 0);
    setUniform1i(programId, "withBumpMap", (quality->isBumpMapSet() && normalMapId > 0) ? 1 : 0);
    setUniform1i(programId, "withVertexColors", 0);
    setUniform1i(programId, "sTexture", 0);
    setUniform1i(programId, "sNormalMap", 1);

    if (textureId > 0) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, (unsigned int)textureId);
    }
    if (normalMapId > 0) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, (unsigned int)normalMapId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glActiveTexture(GL_TEXTURE0);
    }

    glBindVertexArray(vao);

    if (quality->isSurfacesSet()) {
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertexCount);
        glDisable(GL_POLYGON_OFFSET_FILL);
    }

    if (quality->isWiresSet()) {
        unsigned int wireProgram =
            OpenGL4RendererConfigurationShaderSelector::selectSurfaceShaderProgram(nullptr, false, false);
        glUseProgram(wireProgram);
        GLint wireMvp = glGetUniformLocation(wireProgram, "modelViewProjectionLocal");
        if (wireMvp >= 0) glUniformMatrix4fv(wireMvp, 1, GL_FALSE, mvpFloat);
        GLint wireDiffuse = glGetUniformLocation(wireProgram, "diffuseColor");
        if (wireDiffuse >= 0) glUniform3f(wireDiffuse, 1.0f, 1.0f, 1.0f);
        setUniform1i(wireProgram, "withTexture", 0);
        setUniform1i(wireProgram, "withVertexColors", 0);

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(-1.0f, -1.0f);
        glDisable(GL_CULL_FACE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glLineWidth(1.0f);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertexCount);
        glDisable(GL_POLYGON_OFFSET_LINE);
    }

    if (quality->isPointsSet()) {
        unsigned int pointsProgram =
            OpenGL4RendererConfigurationShaderSelector::selectSurfaceShaderProgram(nullptr, false, false);
        glUseProgram(pointsProgram);
        GLint pointsMvp = glGetUniformLocation(pointsProgram, "modelViewProjectionLocal");
        if (pointsMvp >= 0) glUniformMatrix4fv(pointsMvp, 1, GL_FALSE, mvpFloat);
        GLint pointsDiffuse = glGetUniformLocation(pointsProgram, "diffuseColor");
        if (pointsDiffuse >= 0) glUniform3f(pointsDiffuse, 1.0f, 0.0f, 0.0f);
        setUniform1i(pointsProgram, "withTexture", 0);
        setUniform1i(pointsProgram, "withVertexColors", 0);

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glDisable(GL_CULL_FACE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
        glPointSize(4.0f);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertexCount);
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);

    delete[] mvpFloat;
    delete[] modelFloat;
    delete[] modelItFloat;
}

void OpenGL4SphereRenderer::dispose()
{
    if (vao != 0) { glDeleteVertexArrays(1, &vao); vao = 0; }
    if (vboPositions != 0) { glDeleteBuffers(1, &vboPositions); vboPositions = 0; }
    if (vboNormals != 0) { glDeleteBuffers(1, &vboNormals); vboNormals = 0; }
    if (vboUvs != 0) { glDeleteBuffers(1, &vboUvs); vboUvs = 0; }
    if (vboTangents != 0) { glDeleteBuffers(1, &vboTangents); vboTangents = 0; }
    if (vboBinormals != 0) { glDeleteBuffers(1, &vboBinormals); vboBinormals = 0; }

    // The programs belong to OpenGL4RendererConfigurationShaderSelector

    cachedMeridians = -1;
    cachedParallels = -1;
    vertexCount = 0;
}
