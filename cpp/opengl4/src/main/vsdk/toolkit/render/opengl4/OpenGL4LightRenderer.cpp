#include "java/lang/Math.h"
#include <cmath>

#include <java/lang/Math.h>
#include "java/util/ArrayList.txx"
#include <glad/gl.h>
#include <GL/gl.h>
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/gizmo/LightGizmo3DPainter.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LightRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.h"
java::ArrayList<OpenGL4LightRenderer::ActiveLight> OpenGL4LightRenderer::activeLights;
double OpenGL4LightRenderer::scale = 1.0;

void OpenGL4LightRenderer::activate(const Light* light)
{
    if ( light == nullptr ) {
        return;
    }
    for ( size_t i = 0; i < activeLights.size(); i++ ) {
        if ( activeLights.get(i).id == light->getId() ) {
            delete activeLights.get(i).light;
            activeLights.get(i).light = light->copy();
            return;
        }
    }
    activeLights.add(ActiveLight(light->getId(), light->copy()));
}

void OpenGL4LightRenderer::deactivateAll()
{
    for ( size_t i = 0; i < activeLights.size(); i++ ) {
        delete activeLights.get(i).light;
    }
    activeLights.clear();
}

void OpenGL4LightRenderer::getActiveLights(java::ArrayList<Light*>& outLights)
{
    if ( activeLights.isEmpty() ) {
        outLights.add(defaultLight());
        return;
    }
    for ( size_t i = 0; i < activeLights.size(); i++ ) {
        outLights.add(activeLights.get(i).light->copy());
    }
}

/**
@return a new white light at <10, 10, 10>, owned by the caller
*/
Light* OpenGL4LightRenderer::defaultLight()
{
    Light* light = new PointLight(Vector3Dd(10, 10, 10), ColorRgb(1, 1, 1));
    light->setId(0);
    return light;
}
unsigned int OpenGL4LightRenderer::vao = 0;
unsigned int OpenGL4LightRenderer::vboPositions = 0;
unsigned int OpenGL4LightRenderer::vboColors = 0;
unsigned int OpenGL4LightRenderer::program = 0;

unsigned int OpenGL4LightRenderer::compileShader(unsigned int type, const char* source)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool OpenGL4LightRenderer::initIfNeeded()
{
    if (program != 0) return true;

    static const char* kVertexShader =
        "#version 410 core\n"
        "layout(location = 0) in vec3 inPosition;\n"
        "layout(location = 1) in vec3 inColor;\n"
        "uniform mat4 modelViewProjectionLocal;\n"
        "out vec3 fragColor;\n"
        "void main() {\n"
        "  fragColor = inColor;\n"
        "  gl_Position = modelViewProjectionLocal * vec4(inPosition, 1.0);\n"
        "}\n";

    static const char* kFragmentShader =
        "#version 410 core\n"
        "in vec3 fragColor;\n"
        "out vec4 outColor;\n"
        "void main() {\n"
        "  outColor = vec4(fragColor, 1.0);\n"
        "}\n";

    unsigned int vs = compileShader(GL_VERTEX_SHADER, kVertexShader);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    if (vs == 0 || fs == 0) {
        if (vs != 0) glDeleteShader(vs);
        if (fs != 0) glDeleteShader(fs);
        return false;
    }

    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    int ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        glDeleteProgram(program);
        program = 0;
        return false;
    }

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vboPositions);
    glGenBuffers(1, &vboColors);
    return true;
}

void OpenGL4LightRenderer::drawLines(const Matrix4x4d& mvp,
                                     const Gizmo3DDrawList& lines)
{
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LEQUAL);
    OpenGL4LineRenderer::drawLineList(mvp, lines);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void OpenGL4LightRenderer::draw(const Light* light)
{
    draw(light, nullptr, LightGizmoStyle::CROSS);
}

void OpenGL4LightRenderer::draw(const Light* light, Camera* camera)
{
    draw(light, camera, LightGizmoStyle::CROSS);
}

void OpenGL4LightRenderer::draw(const Light* light, Camera* camera, LightGizmoStyle lightGizmoStyle)
{
    draw(light, camera, lightGizmoStyle, false);
}

/**
Draws the gizmo of a light (see `LightGizmo3DPainter`). A selected light is
drawn in the selection color and with thicker lines.
*/
void OpenGL4LightRenderer::draw(const Light* light, Camera* camera,
                                LightGizmoStyle lightGizmoStyle, bool selected)
{
    if ( light == nullptr ) {
        return;
    }
    int viewport[4] = {0, 0, 1, 1};
    glGetIntegerv(GL_VIEWPORT, viewport);

    int viewportWidth = java::Math::max(viewport[2], 1);
    int viewportHeight = java::Math::max(viewport[3], 1);
    Matrix4x4d mvp = Matrix4x4d::identityMatrix();

    if ( camera != nullptr ) {
        camera->updateViewportResize(viewportWidth, viewportHeight);
        mvp = camera->calculateProjectionMatrix();
    }
    Gizmo3DDrawList lines;

    LightGizmo3DPainter::paint(&lines, light, camera, lightGizmoStyle,
        selected, viewportWidth, viewportHeight, scale);
    drawLines(mvp, lines);
}

double OpenGL4LightRenderer::getScale()
{
    return scale;
}

void OpenGL4LightRenderer::setScale(double newScale)
{
    scale = newScale;
}

void OpenGL4LightRenderer::dispose()
{
    if (vboPositions != 0) { glDeleteBuffers(1, &vboPositions); vboPositions = 0; }
    if (vboColors != 0) { glDeleteBuffers(1, &vboColors); vboColors = 0; }
    if (vao != 0) { glDeleteVertexArrays(1, &vao); vao = 0; }
    if (program != 0) { glDeleteProgram(program); program = 0; }
}
