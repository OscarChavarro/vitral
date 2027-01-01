#include <memory>
#include <set>
#include <vector>
#include <gtest/gtest.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderProgramUtil.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderUniforms.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RendererConfigurationShaderSelector.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4FrameBufferReader.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageUploader.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBAImageCompressedRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4Texture.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBImageUncompressedRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBAImageUncompressedRenderer.h"

namespace {
class OpenGL4ContextTest : public ::testing::Test {
protected:
    GLFWwindow* window = nullptr;
    void SetUp() override
    {
        if (!glfwInit()) GTEST_SKIP() << "An X/Wayland display is required (use xvfb-run on Linux)";
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
        window = glfwCreateWindow(32, 32, "Vitral unit tests", nullptr, nullptr);
        if (!window) GTEST_SKIP() << "OpenGL 4.1 core is unavailable";
        glfwMakeContextCurrent(window);
        ASSERT_TRUE(OpenGL4Loader::load(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)));
        OpenGL4ImageRenderer::setShaderBasePath("etc/glslShaders");
    }
    void TearDown() override
    {
        if (window) {
            OpenGL4ImageRenderer::dispose();
            OpenGL4RendererConfigurationShaderSelector::dispose();
            glfwDestroyWindow(window);
        }
        glfwTerminate();
    }
};

GLuint compile(GLenum type, const char* text)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    return shader;
}
}

TEST_F(OpenGL4ContextTest, ShaderCompilationAndLinkFailuresReturnZero)
{
    EXPECT_EQ(0u, OpenGL4ShaderProgramUtil::createProgramFromFiles("missing.glsl", "constantPixelShader.glsl"));
    EXPECT_EQ(0u, OpenGL4ShaderProgramUtil::createProgramFromFiles("invalid.glsl", "constantPixelShader.glsl"));
    EXPECT_EQ(0u, OpenGL4ShaderProgramUtil::createProgramFromFiles("constantVertexShader.glsl", "invalid.glsl"));
    EXPECT_EQ(0u, OpenGL4ShaderProgramUtil::createProgramFromFiles("invalid.glsl", "invalid.glsl"));
    EXPECT_EQ(0u, OpenGL4ShaderProgramUtil::createProgramFromFiles("linkVertex.glsl", "linkFragment.glsl"));
    GLuint program = OpenGL4ShaderProgramUtil::createProgramFromFiles("constantVertexShader.glsl", "constantPixelShader.glsl");
    ASSERT_NE(0u, program);
    EXPECT_TRUE(glIsProgram(program));
    glDeleteProgram(program);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, ShaderSelectionHonorsTextureAndNormalMapAvailability)
{
    using Selector = OpenGL4RendererConfigurationShaderSelector;
    RendererConfiguration quality;
    std::set<GLuint> programs;
    for (int shading = 0; shading <= 4; ++shading) {
        quality.setShadingType(shading);
        quality.setTexture(false);
        quality.setBumpMap(false);
        GLuint plain = Selector::selectSurfaceShaderProgram(&quality, false, false);
        ASSERT_NE(0u, plain);
        EXPECT_TRUE(glIsProgram(plain));
        programs.insert(plain);
        EXPECT_EQ(plain, Selector::selectSurfaceShaderProgram(&quality, true, true));
        quality.setTexture(true);
        GLuint textured = Selector::selectSurfaceShaderProgram(&quality, true, false);
        ASSERT_NE(0u, textured);
        EXPECT_EQ(plain, Selector::selectSurfaceShaderProgram(&quality, false, false));
        programs.insert(textured);
        quality.setBumpMap(true);
        GLuint bump = Selector::selectSurfaceShaderProgram(&quality, true, true);
        ASSERT_NE(0u, bump);
        EXPECT_EQ(textured, Selector::selectSurfaceShaderProgram(&quality, true, false));
        programs.insert(bump);
    }
    EXPECT_EQ(9u, programs.size());
    quality.setShadingType(RendererConfiguration::SHADING_TYPE_NOLIGHT);
    EXPECT_EQ(Selector::selectSurfaceShaderProgram(&quality, false, false),
              Selector::selectSurfaceShaderProgram(nullptr, false, false));
    EXPECT_EQ(Selector::selectSurfaceShaderProgram(&quality, true, false),
              Selector::selectSurfaceShaderProgram(nullptr, true, false));
    for (GLuint id : programs) EXPECT_TRUE(glIsProgram(id));
    Selector::dispose();
    for (GLuint id : programs) EXPECT_FALSE(glIsProgram(id));
    Selector::dispose();
    EXPECT_NE(0u, Selector::selectSurfaceShaderProgram(nullptr, false, false));
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, UniformSettersWriteValuesAndIgnoreAbsentUniforms)
{
    GLuint vertex = compile(GL_VERTEX_SHADER,
        "#version 410 core\nuniform mat4 matrix; uniform vec3 vector; uniform vec3 tint;"
        "uniform vec4 vector4; uniform int integer; uniform float scalar;"
        "void main(){ gl_Position=matrix*(vec4(vector+tint,1)+vector4)*scalar*float(integer); }");
    GLuint fragment = compile(GL_FRAGMENT_SHADER,
        "#version 410 core\nout vec4 color; void main(){color=vec4(1);}");
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex); glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex); glDeleteShader(fragment);
    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    ASSERT_TRUE(linked);
    glUseProgram(program);
    Matrix4x4d matrix = Matrix4x4d::identityMatrix().withVal(0, 3, 5);
    for (const char* name : {"matrix", "absent"}) OpenGL4ShaderUniforms::setMatrix(program, name, matrix);
    for (const char* name : {"vector", "absent"}) OpenGL4ShaderUniforms::setVector3(program, name, Vector3Dd(1, 2, 3));
    for (const char* name : {"tint", "absent"}) OpenGL4ShaderUniforms::setVector3(program, name, ColorRgb(0.25, 0.5, 0.75));
    for (const char* name : {"vector4", "absent"}) OpenGL4ShaderUniforms::setVector4(program, name, Vector4Dd(4, 3, 2, 1));
    for (const char* name : {"integer", "absent"}) OpenGL4ShaderUniforms::setInt(program, name, 7);
    for (const char* name : {"scalar", "absent"}) OpenGL4ShaderUniforms::setFloat(program, name, 0.5);
    float values[16] = {};
    glGetUniformfv(program, glGetUniformLocation(program, "matrix"), values);
    EXPECT_FLOAT_EQ(5, values[12]);
    EXPECT_FLOAT_EQ(1, values[0]); EXPECT_FLOAT_EQ(1, values[15]);
    glGetUniformfv(program, glGetUniformLocation(program, "vector"), values);
    EXPECT_FLOAT_EQ(1, values[0]); EXPECT_FLOAT_EQ(2, values[1]); EXPECT_FLOAT_EQ(3, values[2]);
    glGetUniformfv(program, glGetUniformLocation(program, "tint"), values);
    EXPECT_FLOAT_EQ(0.25, values[0]); EXPECT_FLOAT_EQ(0.5, values[1]); EXPECT_FLOAT_EQ(0.75, values[2]);
    glGetUniformfv(program, glGetUniformLocation(program, "vector4"), values);
    EXPECT_FLOAT_EQ(4, values[0]); EXPECT_FLOAT_EQ(1, values[3]);
    glGetUniformfv(program, glGetUniformLocation(program, "scalar"), values);
    EXPECT_FLOAT_EQ(0.5, values[0]);
    GLint integer = 0;
    glGetUniformiv(program, glGetUniformLocation(program, "integer"), &integer);
    EXPECT_EQ(7, integer);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
    glUseProgram(0);
    glDeleteProgram(program);
}

TEST_F(OpenGL4ContextTest, ShaderActivationSetsCommonUniformsAndResetsOptionalFlags)
{
    using Selector = OpenGL4RendererConfigurationShaderSelector;
    GLuint program = Selector::selectSurfaceShaderProgram(nullptr, false, false);
    ASSERT_NE(0u, program);
    RendererConfiguration quality;
    quality.setTexture(true);
    quality.setUseVertexColors(true);
    Matrix4x4d matrix = Matrix4x4d::identityMatrix().withVal(1, 3, 3);
    Selector::activateShader(program, matrix, &quality, 0.25, 0.5, 0.75);
    GLint value = 0;
    glGetUniformiv(program, glGetUniformLocation(program, "withTexture"), &value);
    EXPECT_EQ(1, value);
    glGetUniformiv(program, glGetUniformLocation(program, "withVertexColors"), &value);
    EXPECT_EQ(1, value);
    float values[16] = {};
    glGetUniformfv(program, glGetUniformLocation(program, "modelViewProjectionLocal"), values);
    EXPECT_FLOAT_EQ(3, values[13]);
    glGetUniformfv(program, glGetUniformLocation(program, "diffuseColor"), values);
    EXPECT_FLOAT_EQ(0.25, values[0]); EXPECT_FLOAT_EQ(0.5, values[1]); EXPECT_FLOAT_EQ(0.75, values[2]);
    Selector::activateShader(program, matrix, nullptr, 1, 1, 1);
    glGetUniformiv(program, glGetUniformLocation(program, "withTexture"), &value);
    EXPECT_EQ(0, value);
    glGetUniformiv(program, glGetUniformLocation(program, "withVertexColors"), &value);
    EXPECT_EQ(0, value);
    Selector::deactivateShader();
    glGetIntegerv(GL_CURRENT_PROGRAM, &value);
    EXPECT_EQ(0, value);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, FramebufferReadsViewportAndFlipsColorAndDepthRows)
{
    glViewport(2, 3, 5, 4);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(1, 0, 0, 1); glClearDepth(0.25);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST); glScissor(2, 3, 5, 1);
    glClearColor(0, 1, 0, 1); glClearDepth(0.75);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    std::unique_ptr<RGBImageUncompressed> color(OpenGL4FrameBufferReader::readColor());
    std::unique_ptr<ZBuffer> depth(OpenGL4FrameBufferReader::readDepth());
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

TEST_F(OpenGL4ContextTest, IndirectIlluminationSchemesComposeEveryLitProgram)
{
    using Selector = OpenGL4RendererConfigurationShaderSelector;
    RendererConfiguration constant;
    RendererConfiguration none;
    none.setIndirectIlluminationModels(IndirectIlluminationModelUtil::NONE);
    for (int shading = 1; shading <= 4; ++shading) {
        for (int variant = 0; variant < 2; ++variant) {
            RendererConfiguration* configurations[] = {&constant, &none};
            for (RendererConfiguration* configuration : configurations) {
                configuration->setShadingType(shading);
                configuration->setTexture(variant == 1);
                configuration->setBumpMap(variant == 1);
            }
            GLuint withAmbient = Selector::selectSurfaceShaderProgram(&constant, true, true);
            GLuint withoutAmbient = Selector::selectSurfaceShaderProgram(&none, true, true);
            ASSERT_NE(0u, withAmbient);
            ASSERT_NE(0u, withoutAmbient);
            EXPECT_NE(withAmbient, withoutAmbient);
            // Each composition is built once
            EXPECT_EQ(withoutAmbient, Selector::selectSurfaceShaderProgram(&none, true, true));
            // Only the constant ambient module reads the emission of the ambient lights
            EXPECT_GE(glGetUniformLocation(withAmbient, "ambientLightsEmission"), 0);
            EXPECT_EQ(-1, glGetUniformLocation(withoutAmbient, "ambientLightsEmission"));
        }
    }
    Selector::dispose();
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, ExtensionLookupMatchesTheCurrentDriver)
{
    EXPECT_FALSE(OpenGL4Loader::load(nullptr));
    EXPECT_FALSE(OpenGL4Loader::isExtensionSupported(nullptr));
    EXPECT_FALSE(OpenGL4Loader::isExtensionSupported("GL_VITRAL_nonexistent_extension"));
    GLint count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    if (count > 0) {
        const char* extension = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, 0));
        ASSERT_NE(nullptr, extension);
        EXPECT_TRUE(OpenGL4Loader::isExtensionSupported(extension));
    }
}

TEST_F(OpenGL4ContextTest, TextureUploadCachingFiltersAndRelease)
{
    RGBImageUncompressed image;
    ASSERT_TRUE(image.init(3, 2)); // Odd RGB row width exercises unpack alignment.
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 3; ++x) image.putPixel(x, y, (char)255, 0, 0);
    EXPECT_EQ(-1, OpenGL4ImageRenderer::activate(nullptr));
    RGBImageUncompressed empty;
    EXPECT_EQ(-1, OpenGL4ImageRenderer::activate(&empty));
    ASSERT_TRUE(empty.init(2, 2));
    EXPECT_GT(OpenGL4ImageRenderer::activate(&empty), 0);
    for (auto filter : {OpenGL4ImageRenderer::TextureFilterMode::NEAREST,
                        OpenGL4ImageRenderer::TextureFilterMode::LINEAR}) {
        OpenGL4ImageRenderer::setTextureFilterMode(filter);
        int id = OpenGL4ImageRenderer::activate(&image);
        ASSERT_GT(id, 0);
        EXPECT_EQ(id, OpenGL4ImageRenderer::activate(&image));
        GLint width = 0, height = 0, mag = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, &mag);
        EXPECT_EQ(3, width); EXPECT_EQ(2, height);
        EXPECT_EQ(filter == OpenGL4ImageRenderer::TextureFilterMode::NEAREST ? GL_NEAREST : GL_LINEAR, mag);
        unsigned char pixels[18] = {};
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        for (int i = 0; i < 6; ++i) {
            EXPECT_EQ(255, pixels[3 * i]); EXPECT_EQ(0, pixels[3 * i + 1]); EXPECT_EQ(0, pixels[3 * i + 2]);
        }
        OpenGL4RGBImageUncompressedRenderer::deactivate(&image);
        OpenGL4RGBImageUncompressedRenderer::unload(&image);
        EXPECT_FALSE(glIsTexture(id));
        OpenGL4RGBImageUncompressedRenderer::unload(&image);
    }
    OpenGL4ImageRenderer::setTextureFilterMode(OpenGL4ImageRenderer::TextureFilterMode::LINEAR);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, RgbaTextureDrawProducesExpectedPixels)
{
    RGBAImageUncompressed image;
    ASSERT_TRUE(image.init(2, 2));
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x) image.putPixel(x, y, 0, (char)255, 0, (char)255);
    RGBAImageUncompressed empty;
    EXPECT_EQ(-1, OpenGL4RGBAImageUncompressedRenderer::activate(nullptr));
    EXPECT_EQ(-1, OpenGL4RGBAImageUncompressedRenderer::activate(&empty));
    int id = OpenGL4ImageRenderer::activate(&image);
    ASSERT_GT(id, 0);
    EXPECT_EQ(id, OpenGL4ImageRenderer::activate(&image));
    glViewport(0, 0, 32, 32);
    glClearColor(1, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    OpenGL4RGBAImageUncompressedRenderer::draw(&image);
    unsigned char pixel[4] = {};
    glReadPixels(16, 16, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    EXPECT_EQ(0, pixel[0]); EXPECT_EQ(255, pixel[1]); EXPECT_EQ(0, pixel[2]);
    OpenGL4RGBAImageUncompressedRenderer::deactivate(&image);
    OpenGL4RGBAImageUncompressedRenderer::unload(&image);
    EXPECT_FALSE(glIsTexture(id));
    OpenGL4RGBAImageUncompressedRenderer::unload(nullptr);
    OpenGL4RGBAImageUncompressedRenderer::unload(&image);
    OpenGL4ImageRenderer::dispose();
    OpenGL4ImageRenderer::dispose();
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

namespace {
/// The components that a level of the active texture has, four by pixel
std::vector<int> readLevel(GLenum target, int level, int pixelCount)
{
    std::vector<unsigned char> bytes(static_cast<size_t>(4 * pixelCount));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glGetTexImage(target, level, GL_RGBA, GL_UNSIGNED_BYTE, bytes.data());
    return std::vector<int>(bytes.begin(), bytes.end());
}

GLuint boundTexture(int unit)
{
    GLint id = 0;
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &id);
    return static_cast<GLuint>(id);
}

/// Two rows of two gray pixels, from the top: 10 11 and 12 13, whose mean is 11.5
std::unique_ptr<Image> createGray()
{
    std::unique_ptr<Image> image(ImageOperations::createImage(1, 2, 2));
    for (int i = 0; i < 4; ++i) image->getRawImageDirectBuffer()[i] = static_cast<char>(10 + i);
    return image;
}

/// 4 x 4, 2 x 2 and 1 x 1 pixels of one color each: the first of its two colors
RGBAImageCompressed* createBlock(int size, unsigned char low, unsigned char high)
{
    char block[8] = {static_cast<char>(low), static_cast<char>(high), 0, 0, 0, 0, 0, 0};
    RGBAImageCompressed* image = new RGBAImageCompressed();
    image->initCompressed(size, size, RGBAImageCompressed::COMPRESSION_DXT1, block, 8);
    return image;
}
}

TEST_F(OpenGL4ContextTest, given_aTexture_when_activated_then_onlyItsUnitChanges)
{
    OpenGL4Texture first(GL_TEXTURE_2D, GL_RGBA8, 4, 2, 1, 3);
    OpenGL4Texture second(GL_TEXTURE_2D, GL_RGBA8, 1, 1);
    first.activate(3);
    second.activate(5);
    GLint unit = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &unit);
    EXPECT_EQ(GL_TEXTURE5, unit);
    EXPECT_EQ(first.getIdentifier(), boundTexture(3));
    EXPECT_EQ(second.getIdentifier(), boundTexture(5));
    first.deactivate(3);
    EXPECT_EQ(0u, boundTexture(3));
    EXPECT_EQ(second.getIdentifier(), boundTexture(5));
    second.deactivate(5);
    const GLuint left = first.detach();
    EXPECT_TRUE(glIsTexture(left));
    glDeleteTextures(1, &left);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, given_anImage_when_uploadedWithEachMipmap_then_theLevelsAreTheAskedOnes)
{
    using Mipmaps = OpenGL4ImageUploader::Mipmaps;
    const std::unique_ptr<Image> image = createGray();
    const std::unique_ptr<OpenGL4Texture> none(OpenGL4ImageUploader::createTexture(*image, Mipmaps::NONE));
    const std::unique_ptr<OpenGL4Texture> down(OpenGL4ImageUploader::createTexture(*image, Mipmaps::ROUNDED_DOWN));
    const std::unique_ptr<OpenGL4Texture> nearest(OpenGL4ImageUploader::createTexture(*image, Mipmaps::ROUNDED_NEAREST));
    const std::unique_ptr<OpenGL4Texture> hardware(OpenGL4ImageUploader::createTexture(*image, Mipmaps::HARDWARE));
    EXPECT_EQ(1, none->getLevelCount());
    EXPECT_EQ(2, down->getLevelCount());
    // The bottom row is the first one of the texture
    down->activate(0);
    const std::vector<int> whole = readLevel(GL_TEXTURE_2D, 0, 4);
    EXPECT_EQ(12, whole[0]); EXPECT_EQ(13, whole[4]); EXPECT_EQ(10, whole[8]); EXPECT_EQ(11, whole[12]);
    EXPECT_EQ(11, readLevel(GL_TEXTURE_2D, 1, 1)[0]);
    GLint swizzle[4] = {};
    glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
    EXPECT_EQ(GL_RED, swizzle[1]); EXPECT_EQ(GL_RED, swizzle[2]); EXPECT_EQ(GL_ONE, swizzle[3]);
    nearest->activate(0);
    EXPECT_EQ(12, readLevel(GL_TEXTURE_2D, 1, 1)[0]);
    hardware->activate(0);
    EXPECT_NEAR(12, readLevel(GL_TEXTURE_2D, 1, 1)[0], 1);
    const std::unique_ptr<OpenGL4Texture> fromTop(OpenGL4ImageUploader::createTexture(*image, Mipmaps::NONE, true));
    fromTop->activate(0);
    EXPECT_EQ(10, readLevel(GL_TEXTURE_2D, 0, 4)[0]);
    RGBAImageUncompressed empty;
    EXPECT_EQ(nullptr, OpenGL4ImageUploader::createTexture(empty, Mipmaps::NONE));
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, given_sixSides_when_theCubeIsMade_then_eachOneHasItsLevels)
{
    using Mipmaps = OpenGL4ImageUploader::Mipmaps;
    std::vector<std::unique_ptr<Image>> owned;
    const Image* sides[6] = {};
    for (int i = 0; i < 6; ++i) {
        owned.emplace_back(ImageOperations::createImage(3, 2, 2));
        for (int j = 0; j < 12; ++j) owned.back()->getRawImageDirectBuffer()[j] = static_cast<char>(10 * i);
        sides[i] = owned.back().get();
    }
    for (Mipmaps mipmaps : {Mipmaps::ROUNDED_NEAREST, Mipmaps::HARDWARE}) {
        const std::unique_ptr<OpenGL4Texture> cube(OpenGL4ImageUploader::createCubeMap(sides, mipmaps));
        ASSERT_NE(nullptr, cube);
        cube->activate(0);
        for (int i = 0; i < 6; ++i) {
            const GLenum side = GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(i);
            EXPECT_EQ(10 * i, readLevel(side, 0, 4)[0]);
            EXPECT_EQ(10 * i, readLevel(side, 1, 1)[1]);
        }
    }
    const std::unique_ptr<Image> other(ImageOperations::createImage(3, 1, 1));
    sides[4] = other.get();
    EXPECT_EQ(nullptr, OpenGL4ImageUploader::createCubeMap(sides, Mipmaps::NONE));
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, given_aCubeMapBackground_when_itsCubeIsMade_then_theFacesAreTheOnesOfOpenGL)
{
    using Mipmaps = OpenGL4ImageUploader::Mipmaps;
    RGBAImageUncompressed images[CubeMapBackground::SIDE_COUNT];
    for (int i = 0; i < CubeMapBackground::SIDE_COUNT; ++i) {
        ASSERT_TRUE(images[i].init(2, 2));
        for (int j = 0; j < 4; ++j) images[i].putPixel(j % 2, j / 2, static_cast<char>(10*i + j), 0, 0, 1);
    }
    const CubeMapBackground background(nullptr, &images[0], &images[1], &images[2], &images[3], &images[4], &images[5]);
    const std::unique_ptr<OpenGL4Texture> cube(
        OpenGL4ImageUploader::createCubeMap(background, Mipmaps::ROUNDED_DOWN));
    ASSERT_NE(nullptr, cube);
    cube->activate(0);
    // The first texel is the bottom left one of the turned image: the top right one around the cube
    const int firsts[6] = {11, 31, 52, 42, 21, 1};
    for (int i = 0; i < 6; ++i) {
        EXPECT_EQ(firsts[i], readLevel(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(i), 0, 4)[0]) << i;
        EXPECT_EQ(firsts[i] / 10 * 10 + 1, readLevel(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(i), 1, 1)[0]);
    }
    const CubeMapBackground missing(nullptr, &images[0], &images[1], &images[2], &images[3], &images[4], nullptr);
    EXPECT_EQ(nullptr, OpenGL4ImageUploader::createCubeMap(missing, Mipmaps::NONE));
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, given_anImage_when_activatedWithoutMipmaps_then_itHasOnlyItself)
{
    RGBAImageUncompressed image;
    ASSERT_TRUE(image.init(4, 4));
    ASSERT_GT(OpenGL4RGBAImageUncompressedRenderer::activate(&image, 0, OpenGL4ImageUploader::Mipmaps::NONE), 0);
    GLint width = -1;
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 1, GL_TEXTURE_WIDTH, &width);
    EXPECT_EQ(0, width);
    OpenGL4RGBAImageUncompressedRenderer::unload(&image);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, given_compressedLevels_when_uploaded_then_theyAreKept)
{
    if (!OpenGL4ImageUploader::isCompressionSupported()) GTEST_SKIP() << "S3TC textures are unavailable";
    // In 5, 6 and 5 bits: red, green and blue
    java::ArrayList<RGBAImageCompressed*> levels;
    levels.add(createBlock(4, 0x00, 0xf8));
    levels.add(createBlock(2, 0xe0, 0x07));
    levels.add(createBlock(1, 0x1f, 0x00));
    {
        const std::unique_ptr<OpenGL4Texture> texture(OpenGL4ImageUploader::createTexture(levels));
        ASSERT_NE(nullptr, texture);
        EXPECT_EQ(3, texture->getLevelCount());
        texture->activate(2);
        EXPECT_EQ(255, readLevel(GL_TEXTURE_2D, 0, 16)[0]);
        EXPECT_EQ(255, readLevel(GL_TEXTURE_2D, 1, 4)[1]);
        EXPECT_EQ(255, readLevel(GL_TEXTURE_2D, 2, 1)[2]);
    }
    const int id = OpenGL4RGBAImageCompressedRenderer::activate(levels, 4);
    ASSERT_GT(id, 0);
    EXPECT_EQ(static_cast<GLuint>(id), boundTexture(4));
    EXPECT_EQ(id, OpenGL4RGBAImageCompressedRenderer::activate(levels, 1));
    EXPECT_EQ(static_cast<GLuint>(id), boundTexture(1));
    EXPECT_EQ(255, readLevel(GL_TEXTURE_2D, 2, 1)[2]);
    EXPECT_EQ(nullptr, OpenGL4ImageUploader::createTexture(java::ArrayList<RGBAImageCompressed*>()));
    OpenGL4RGBAImageCompressedRenderer::unload(levels.get(0));
    EXPECT_FALSE(glIsTexture(static_cast<GLuint>(id)));
    for (long i = 0; i < levels.size(); ++i) delete levels.get(i);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, given_anImage_when_activatedInAUnit_then_itIsThereWithMipmaps)
{
    RGBAImageUncompressed image;
    ASSERT_TRUE(image.init(4, 4));
    const int id = OpenGL4ImageRenderer::activate(&image, 6);
    ASSERT_GT(id, 0);
    EXPECT_EQ(static_cast<GLuint>(id), boundTexture(6));
    GLint width = 0;
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 2, GL_TEXTURE_WIDTH, &width);
    EXPECT_EQ(1, width);
    EXPECT_EQ(id, OpenGL4ImageRenderer::activate(&image));
    EXPECT_EQ(static_cast<GLuint>(id), boundTexture(0));
    OpenGL4RGBAImageUncompressedRenderer::unload(&image);
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}

TEST_F(OpenGL4ContextTest, given_aNurbsCurveAndASurface_when_drawn_then_theyCoverTheirPixels)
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
        ASSERT_TRUE(OpenGL4GeometryRenderer::isSupported(geometries[i]));
        glViewport(0, 0, 32, 32);
        glClearColor(1, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        OpenGL4GeometryRenderer::draw(geometries[i], &camera, &light, &material, &quality, nullptr, nullptr, Matrix4x4d());
        std::vector<unsigned char> pixels(32 * 32 * 4);
        glReadPixels(0, 0, 32, 32, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        int covered = 0;
        for (int p = 0; p < 32 * 32; ++p) covered += pixels[4 * p + 1] > 0 ? 1 : 0;
        if (i == 0) { EXPECT_GT(covered, 32); EXPECT_LT(covered, 32 * 32); }
        else { EXPECT_GE(covered, 4); EXPECT_LE(covered, 64); }
        EXPECT_EQ(255, pixels[0]); EXPECT_EQ(0, pixels[1]);
    }
    OpenGL4GeometryRenderer::dispose();
    EXPECT_EQ(GL_NO_ERROR, glGetError());
}
