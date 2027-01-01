#include <memory>
#include <vector>
#include <gtest/gtest.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1FrameBufferReader.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RGBImageUncompressedRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RGBAImageUncompressedRenderer.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"

namespace {
class OpenGL1ContextTest : public ::testing::Test {
protected:
    GLFWwindow* window = nullptr;
    void SetUp() override
    {
        if (!glfwInit()) GTEST_SKIP() << "An X/Wayland display is required (use xvfb-run on Linux)";
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        window = glfwCreateWindow(32, 32, "Vitral legacy GL tests", nullptr, nullptr);
        if (!window) GTEST_SKIP() << "An OpenGL compatibility context is unavailable";
        glfwMakeContextCurrent(window);
    }
    void TearDown() override
    {
        if (window) {
            OpenGL1ImageRenderer::dispose();
            glfwDestroyWindow(window);
        }
        glfwTerminate();
    }
};
}

TEST_F(OpenGL1ContextTest, FramebufferReadsViewportAndFlipsColorAndDepthRows)
{
    glViewport(2, 3, 5, 4);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(1, 0, 0, 1); glClearDepth(0.25);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST); glScissor(2, 3, 5, 1);
    glClearColor(0, 1, 0, 1); glClearDepth(0.75);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    std::unique_ptr<RGBImageUncompressed> color(OpenGL1FrameBufferReader::readColor());
    std::unique_ptr<ZBuffer> depth(OpenGL1FrameBufferReader::readDepth());
    ASSERT_EQ(5, color->getXSize()); ASSERT_EQ(4, color->getYSize());
    ASSERT_EQ(5, depth->getXSize()); ASSERT_EQ(4, depth->getYSize());
    RGBPixel pixel;
    color->getPixelRgb(0, 0, &pixel);
    EXPECT_EQ(255, static_cast<unsigned char>(pixel.getR()));
    EXPECT_EQ(0, static_cast<unsigned char>(pixel.getG()));
    color->getPixelRgb(0, 3, &pixel);
    EXPECT_EQ(0, static_cast<unsigned char>(pixel.getR()));
    EXPECT_EQ(255, static_cast<unsigned char>(pixel.getG()));
    EXPECT_NEAR(0.25, depth->getDepth(0, 0), 1e-6);
    EXPECT_NEAR(0.75, depth->getDepth(0, 3), 1e-6);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL1ContextTest, TextureUploadCachingFiltersAndRelease)
{
    RGBImageUncompressed image;
    ASSERT_TRUE(image.init(2, 2)); // RGB rows still require unpack alignment 1.
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x) image.putPixel(x, y, (char)255, 0, 0);
    EXPECT_EQ(-1, OpenGL1ImageRenderer::activate(nullptr));
    RGBImageUncompressed empty;
    EXPECT_EQ(-1, OpenGL1ImageRenderer::activate(&empty));
    ASSERT_TRUE(empty.init(2, 2));
    EXPECT_GT(OpenGL1ImageRenderer::activate(&empty), 0);
    for (auto filter : {OpenGL1ImageRenderer::TextureFilterMode::NEAREST,
                        OpenGL1ImageRenderer::TextureFilterMode::LINEAR}) {
        OpenGL1ImageRenderer::setTextureFilterMode(filter);
        int id = OpenGL1ImageRenderer::activate(&image);
        ASSERT_GT(id, 0);
        EXPECT_EQ(id, OpenGL1ImageRenderer::activate(&image));
        GLint width = 0, height = 0, mag = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, &mag);
        EXPECT_EQ(2, width); EXPECT_EQ(2, height);
        EXPECT_EQ(filter == OpenGL1ImageRenderer::TextureFilterMode::NEAREST ? GL_NEAREST : GL_LINEAR, mag);
        unsigned char pixels[12] = {};
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        for (int i = 0; i < 4; ++i) {
            EXPECT_EQ(255, pixels[3 * i]); EXPECT_EQ(0, pixels[3 * i + 1]); EXPECT_EQ(0, pixels[3 * i + 2]);
        }
        OpenGL1RGBImageUncompressedRenderer::deactivate(&image);
        OpenGL1RGBImageUncompressedRenderer::unload(&image);
        EXPECT_FALSE(glIsTexture(id));
        OpenGL1RGBImageUncompressedRenderer::unload(&image);
    }
    OpenGL1ImageRenderer::setTextureFilterMode(OpenGL1ImageRenderer::TextureFilterMode::LINEAR);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL1ContextTest, RgbaTextureDrawProducesExpectedPixels)
{
    RGBAImageUncompressed image;
    ASSERT_TRUE(image.init(2, 2));
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x) image.putPixel(x, y, 0, (char)255, 0, (char)255);
    RGBAImageUncompressed empty;
    EXPECT_EQ(-1, OpenGL1RGBAImageUncompressedRenderer::activate(nullptr));
    EXPECT_EQ(-1, OpenGL1RGBAImageUncompressedRenderer::activate(&empty));
    int id = OpenGL1ImageRenderer::activate(&image);
    ASSERT_GT(id, 0);
    EXPECT_EQ(id, OpenGL1ImageRenderer::activate(&image));
    glViewport(0, 0, 32, 32);
    glClearColor(1, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    OpenGL1RGBAImageUncompressedRenderer::draw(&image);
    unsigned char pixel[4] = {};
    glReadPixels(16, 16, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    EXPECT_EQ(0, pixel[0]); EXPECT_EQ(255, pixel[1]); EXPECT_EQ(0, pixel[2]);
    OpenGL1RGBAImageUncompressedRenderer::deactivate(&image);
    OpenGL1RGBAImageUncompressedRenderer::unload(&image);
    EXPECT_FALSE(glIsTexture(id));
    OpenGL1RGBAImageUncompressedRenderer::unload(nullptr);
    OpenGL1RGBAImageUncompressedRenderer::unload(&image);
    OpenGL1ImageRenderer::dispose();
    OpenGL1ImageRenderer::dispose();
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL1ContextTest, given_aNurbsCurveAndASurface_when_drawn_then_theyCoverTheirPixels)
{
    // A plane of 2 x 2 in front of the camera, and a line of the same size
    RangedArray<double> knots(1, 2);
    RangedArray<int> multiplicities(1, 2);
    knots(1) = 0; knots(2) = 1;
    multiplicities(1) = 2; multiplicities(2) = 2;
    RangedArray2D<Vector3Dd> poles(1, 2, 1, 2);
    poles.setValue(1, 1, Vector3Dd(0, -1, -1)); poles.setValue(1, 2, Vector3Dd(0, -1, 1));
    poles.setValue(2, 1, Vector3Dd(0, 1, -1)); poles.setValue(2, 2, Vector3Dd(0, 1, 1));
    NurbsSurface surface(poles, knots, knots, multiplicities, multiplicities, 1, 1);
    RangedArray<Vector3Dd> ends(1, 2);
    ends(1) = Vector3Dd(0, -1, 0); ends(2) = Vector3Dd(0, 1, 0);
    NurbsCurve curve(ends, knots, multiplicities, 1);

    Camera camera;
    camera.setPosition(Vector3Dd(-5, 0, 0));
    camera.setFocusedPositionDirect(Vector3Dd(0, 0, 0));
    camera.updateViewportResize(32, 32);
    camera.updateVectors();
    PointLight light(Vector3Dd(-5, 0, 0), ColorRgb(1, 1, 1));
    SimpleMaterial material;
    RendererConfiguration quality;
    quality.setWireColor(ColorRgb(0, 1, 0));
    Geometry* geometries[2] = {&surface, &curve};

    for (int i = 0; i < 2; ++i) {
        ASSERT_TRUE(OpenGL1GeometryRenderer::isSupported(geometries[i]));
        glViewport(0, 0, 32, 32);
        glClearColor(1, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        OpenGL1GeometryRenderer::draw(geometries[i], &camera, &light, &material, &quality, nullptr, nullptr, Matrix4x4d());
        std::vector<unsigned char> pixels(32 * 32 * 4);
        glReadPixels(0, 0, 32, 32, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        int covered = 0;
        for (int p = 0; p < 32 * 32; ++p) covered += pixels[4 * p + 1] > 0 ? 1 : 0;
        if (i == 0) { EXPECT_GT(covered, 32); EXPECT_LT(covered, 32 * 32); }
        else { EXPECT_GE(covered, 4); EXPECT_LE(covered, 64); }
        EXPECT_EQ(255, pixels[0]); EXPECT_EQ(0, pixels[1]);
    }
    OpenGL1GeometryRenderer::dispose();
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}
