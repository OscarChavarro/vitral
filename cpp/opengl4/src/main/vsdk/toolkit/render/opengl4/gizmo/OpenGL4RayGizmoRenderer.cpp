#include "java/lang/String.h"
#include <cmath>
#include <cstdio>

#include <glad/gl.h>
#include <GL/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderUniforms.h"
#include "vsdk/toolkit/render/opengl4/volume/OpenGL4ArrowRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4CameraRenderer.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4RayGizmoRenderer.h"
#include "vsdk/toolkit/render/opengl4/volume/OpenGL4SphereRenderer.h"

unsigned int OpenGL4RayGizmoRenderer::indicatorVao = 0;
unsigned int OpenGL4RayGizmoRenderer::indicatorPositionVbo = 0;
unsigned int OpenGL4RayGizmoRenderer::indicatorNormalVbo = 0;
unsigned int OpenGL4RayGizmoRenderer::indicatorUvVbo = 0;
unsigned int OpenGL4RayGizmoRenderer::indicatorProgram = 0;
bool OpenGL4RayGizmoRenderer::initialized = false;

void OpenGL4RayGizmoRenderer::draw(RayGizmo* gizmo, Camera* camera, const java::ArrayList<Light*>& lights)
{
    if ( gizmo == 0 || camera == 0 || !gizmo->isVisible() ) {
        return;
    }
    PointLight headLight(camera->getPosition(), ColorRgb(1, 1, 1));
    java::ArrayList<Light*> activeLights =
        RayGizmo::selectLights(lights, camera, &headLight);
    RendererConfiguration quality = RayGizmo::createSurfaceQuality();
    Matrix4x4d projection = OpenGL4CameraRenderer::activate(camera);
    SimpleScene* scene = gizmo->buildScene(camera);

    java::ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();
    for ( long i = 0; i < bodies.size(); i++ ) {
        SimpleBody* body = bodies.get(i);
        if ( body == 0 || body->getGeometry() == 0 || body->getMaterial() == 0 ) {
            continue;
        }

        Geometry* geom = body->getGeometry();
        Matrix4x4d modelMatrix = body->getTransformationMatrix();
        SimpleMaterial* material = body->getMaterial();

        Arrow* arrow = dynamic_cast<Arrow*>(geom);
        if ( arrow != 0 ) {
            OpenGL4ArrowRenderer::draw(arrow, modelMatrix, projection, camera, activeLights, material, &quality);
            continue;
        }

        Sphere* sphere = dynamic_cast<Sphere*>(geom);
        if ( sphere != 0 ) {
            OpenGL4SphereRenderer::draw(
                sphere, camera, activeLights.get(0), material, &quality,
                0, 0, modelMatrix, 16, 12);
        }
    }

    if ( gizmo->isRollIndicatorEnabled() && ensureIndicatorProgram() &&
         ensureIndicatorMesh() ) {
        drawIndicator(gizmo->getRollIndicatorTransformation(camera),
            projection, camera, activeLights);
    }
    delete scene;

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void OpenGL4RayGizmoRenderer::dispose()
{
    OpenGL4ArrowRenderer::dispose();
    OpenGL4SphereRenderer::dispose();

    if ( indicatorPositionVbo != 0 ) { glDeleteBuffers(1, &indicatorPositionVbo); indicatorPositionVbo = 0; }
    if ( indicatorNormalVbo != 0 ) { glDeleteBuffers(1, &indicatorNormalVbo); indicatorNormalVbo = 0; }
    if ( indicatorUvVbo != 0 ) { glDeleteBuffers(1, &indicatorUvVbo); indicatorUvVbo = 0; }
    if ( indicatorVao != 0 ) { glDeleteVertexArrays(1, &indicatorVao); indicatorVao = 0; }
    if ( indicatorProgram != 0 ) { glDeleteProgram(indicatorProgram); indicatorProgram = 0; }
    initialized = false;
}

bool OpenGL4RayGizmoRenderer::ensureIndicatorMesh()
{
    if ( initialized ) {
        return true;
    }
    uploadIndicatorMesh();
    initialized = true;
    return true;
}

bool OpenGL4RayGizmoRenderer::ensureIndicatorProgram()
{
    if ( indicatorProgram != 0 ) {
        return true;
    }
    indicatorProgram = buildProgram("gouraudTextureVertexShader.glsl", "gouraudTexturePixelShader.glsl");
    return indicatorProgram != 0;
}

void OpenGL4RayGizmoRenderer::uploadIndicatorMesh()
{
    RayGizmo::RollIndicatorMesh mesh = RayGizmo::buildRollIndicatorMesh();

    glGenVertexArrays(1, &indicatorVao);
    glGenBuffers(1, &indicatorPositionVbo);
    glGenBuffers(1, &indicatorNormalVbo);
    glGenBuffers(1, &indicatorUvVbo);

    glBindVertexArray(indicatorVao);
    uploadBuffer(indicatorPositionVbo, 0, 3, mesh.positions, 9);
    uploadBuffer(indicatorNormalVbo, 1, 3, mesh.normals, 9);
    uploadBuffer(indicatorUvVbo, 2, 2, mesh.uvs, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void OpenGL4RayGizmoRenderer::drawIndicator(
    const Matrix4x4d& indicatorModelMatrix,
    const Matrix4x4d& projection,
    const Camera* camera,
    const java::ArrayList<Light*>& lights)
{
    Matrix4x4d indicatorMvp = projection.multiply(indicatorModelMatrix);
    Matrix4x4d indicatorModelIt = indicatorModelMatrix.invert().transpose();
    SimpleMaterial material = RayGizmo::createRollIndicatorMaterial();

    glUseProgram(indicatorProgram);
    OpenGL4ShaderUniforms::setMatrix(indicatorProgram, "modelViewProjectionLocal", indicatorMvp);
    OpenGL4ShaderUniforms::setMatrix(indicatorProgram, "modelViewLocal", indicatorModelMatrix);
    OpenGL4ShaderUniforms::setMatrix(indicatorProgram, "modelViewITLocal", indicatorModelIt);
    OpenGL4ShaderUniforms::setVector3(indicatorProgram, "cameraPositionGlobal", camera->getPosition());

    int lightCount = 0;
    for ( long i = 0; i < lights.size(); i++ ) {
        Light* light = lights.get(i);
        if ( light == 0 ) {
            continue;
        }
        char name[64];
        std::snprintf(name, sizeof(name), "lightPositionsGlobal[%d]", lightCount);
        OpenGL4ShaderUniforms::setVector3(indicatorProgram, name, light->getPosition());
        std::snprintf(name, sizeof(name), "lightColorsGlobal[%d]", lightCount);
        OpenGL4ShaderUniforms::setVector3(indicatorProgram, name, light->getEmission());
        lightCount++;
    }
    OpenGL4ShaderUniforms::setInt(indicatorProgram, "numberOfLights", lightCount);
    OpenGL4ShaderUniforms::setVector3(indicatorProgram, "ambientColor", material.getAmbient());
    OpenGL4ShaderUniforms::setVector3(indicatorProgram, "diffuseColor", material.getDiffuse());
    OpenGL4ShaderUniforms::setVector3(indicatorProgram, "specularColor", material.getSpecular());
    OpenGL4ShaderUniforms::setFloat(indicatorProgram, "phongExponent", (float)material.getPhongExponent());
    OpenGL4ShaderUniforms::setInt(indicatorProgram, "withTexture", 0);
    OpenGL4ShaderUniforms::setInt(indicatorProgram, "withBumpMap", 0);
    OpenGL4ShaderUniforms::setInt(indicatorProgram, "withVertexColors", 0);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glDisable(GL_CULL_FACE);

    glBindVertexArray(indicatorVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glUseProgram(0);
}

void OpenGL4RayGizmoRenderer::uploadBuffer(unsigned int bufferId, int attrib, int size, const float* data, int count)
{
    glBindBuffer(GL_ARRAY_BUFFER, bufferId);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(count * sizeof(float)), data, GL_STATIC_DRAW);
    glEnableVertexAttribArray((GLuint)attrib);
    glVertexAttribPointer((GLuint)attrib, size, GL_FLOAT, GL_FALSE, 0, 0);
}

unsigned int OpenGL4RayGizmoRenderer::buildProgram(const char* vsFile, const char* fsFile)
{
    java::String vsSource = findShaderSource(vsFile);
    java::String fsSource = findShaderSource(fsFile);
    if ( vsSource.isEmpty() || fsSource.isEmpty() ) {
        std::fprintf(stderr, "OpenGL4RayGizmoRenderer shader not found: %s / %s\n", vsFile, fsFile);
        return 0;
    }

    unsigned int vs = compileShader(GL_VERTEX_SHADER, vsSource.c_str());
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fsSource.c_str());
    if ( vs == 0 || fs == 0 ) {
        if ( vs != 0 ) glDeleteShader(vs);
        if ( fs != 0 ) glDeleteShader(fs);
        return 0;
    }

    unsigned int program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    int ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if ( !ok ) {
        char log[4096];
        glGetProgramInfoLog(program, sizeof(log), 0, log);
        std::fprintf(stderr, "OpenGL4RayGizmoRenderer link error: %s\n", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

unsigned int OpenGL4RayGizmoRenderer::compileShader(unsigned int type, const char* source)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, 0);
    glCompileShader(shader);
    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if ( !ok ) {
        char log[4096];
        glGetShaderInfoLog(shader, sizeof(log), 0, log);
        std::fprintf(stderr, "OpenGL4RayGizmoRenderer shader compile error: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

java::String OpenGL4RayGizmoRenderer::readTextFile(const java::String& path)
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

java::String OpenGL4RayGizmoRenderer::findShaderSource(const java::String& shaderFileName)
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

