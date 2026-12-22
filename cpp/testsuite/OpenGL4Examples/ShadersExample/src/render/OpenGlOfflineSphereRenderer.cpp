#include "../model/ShadersModel.h"
#include "OpenGlOfflineSphereRenderer.h"
#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/volume/OpenGL4SphereRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MatrixRenderer.h"

RGBImageUncompressed* OpenGlOfflineSphereRenderer::render(
    ShadersModel* model,
    const Matrix4x4d& modelRotation,
    int width,
    int height)
{
    if (!model) return 0;
    if (!glfwInit()) return 0;
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    GLFWwindow* window = glfwCreateWindow(width, height, "offline", 0, 0);
    if (!window) { glfwTerminate(); return 0; }
    glfwMakeContextCurrent(window);
    if (!OpenGL4Loader::load(glfwGetProcAddress)) { glfwDestroyWindow(window); glfwTerminate(); return 0; }

    model->camera->updateViewportResize(width, height);
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if ( model->geometryFixture != 0 ) {
        // The drawable mesh of the same geometry the software path traces,
        // under its lights: a white ambient light and the point light
        AmbientLight ambientLight(ColorRgb(1, 1, 1));
        java::ArrayList<Light*> lights;
        lights.add(&ambientLight);
        lights.add(model->light);
        OpenGL4GeometryRenderer::draw(
            model->geometryFixture->getDrawableMesh(),
            model->camera,
            &lights,
            &model->getActiveMaterialForCurrentShading(),
            &model->quality,
            0,
            0,
            modelRotation);
    }
    else {
        // The lights of the software path: a white ambient light and the point light
        AmbientLight ambientLight(ColorRgb(1, 1, 1));
        java::ArrayList<Light*> lights;
        lights.add(&ambientLight);
        lights.add(model->light);
        OpenGL4SphereRenderer::draw(
            model->sphere,
            model->camera,
            &lights,
            &model->getActiveMaterialForCurrentShading(),
            &model->quality,
            model->textureMap,
            model->bumpMapHeightRgb,
            modelRotation,
            model->sphereMeridians,
            model->sphereParallels);
    }

    glFinish();

    unsigned char* bytes = new unsigned char[(size_t)width * (size_t)height * 3u]();
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, bytes);

    RGBImageUncompressed* image = new RGBImageUncompressed();
    image->init(width, height);
    size_t pos = 0;
    for (int y = height - 1; y >= 0; y--) {
        for (int x = 0; x < width; x++) {
            image->putPixel(x, y, (char)bytes[pos], (char)bytes[pos + 1], (char)bytes[pos + 2]);
            pos += 3;
        }
    }
    delete[] bytes;

    OpenGL4SphereRenderer::dispose();
    OpenGL4GeometryRenderer::dispose();
    OpenGL4ImageRenderer::dispose();
    OpenGL4MatrixRenderer::release();
    glfwDestroyWindow(window);
    glfwTerminate();
    return image;
}
