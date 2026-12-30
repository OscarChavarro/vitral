#include <cstdio>
#include <cstdlib>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "java/io/File.h"
#include "java/lang/Exception.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "OfflineRasterizationOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4BackgroundRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RendererConfigurationShaderSelector.h"

static const char* SCENE_SAMPLES_PATH = "../../../../etc/geometry/mitscenes/";
static const int EXIT_CODE_READ_ERROR = -1;
static const int EXIT_CODE_IMAGE_ERROR = 1;
static const int EXIT_CODE_REFERENCE_MISMATCH = 2;
static const int EXIT_CODE_OPENGL_ERROR = 3;

/**
The same choices of RaytracingOfflineExample: textures when the scene has
them, and Phong shading (which applies the bump map) when it has normal maps
*/
static void optimizeRendererConfigurationForScene(SimpleScene* scene, RendererConfiguration* rendererConfiguration)
{
    bool hasTextures = false;
    bool hasNormalMaps = false;
    java::ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();

    for ( long int i = 0; i < bodies.size(); i++ ) {
        SimpleBody* body = bodies.get(i);
        if ( body->getTexture() != 0 ) hasTextures = true;
        if ( body->getNormalMap() != 0 ) hasNormalMaps = true;
    }
    rendererConfiguration->setTexture(hasTextures);
    rendererConfiguration->setBumpMap(hasNormalMaps);
    if ( hasNormalMaps ) {
        rendererConfiguration->setShadingType(RendererConfiguration::SHADING_TYPE_PHONG);
    }
}

/**
A framebuffer object with a color and a depth buffer of the size of the image
*/
class OffscreenFramebuffer {
  private:
    GLuint framebuffer;
    GLuint colorBuffer;
    GLuint depthBuffer;

  public:
    OffscreenFramebuffer() : framebuffer(0), colorBuffer(0), depthBuffer(0) {}

    bool create(int width, int height)
    {
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glGenRenderbuffers(1, &colorBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, colorBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colorBuffer);
        glGenRenderbuffers(1, &depthBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);
        return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    }

    void dispose()
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        if ( colorBuffer != 0 ) glDeleteRenderbuffers(1, &colorBuffer);
        if ( depthBuffer != 0 ) glDeleteRenderbuffers(1, &depthBuffer);
        if ( framebuffer != 0 ) glDeleteFramebuffers(1, &framebuffer);
        colorBuffer = depthBuffer = framebuffer = 0;
    }
};

/**
@return the pixels of the current framebuffer, top row first
*/
static void readPixels(RGBImageUncompressed* image)
{
    int width = image->getXSize();
    int height = image->getYSize();
    unsigned char* bytes = new unsigned char[(size_t)width * (size_t)height * 3u];
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, bytes);
    size_t position = 0;
    for ( int y = height - 1; y >= 0; y-- ) {
        for ( int x = 0; x < width; x++ ) {
            image->putPixel(x, y, (char)bytes[position], (char)bytes[position + 1], (char)bytes[position + 2]);
            position += 3;
        }
    }
    delete[] bytes;
}

static void drawScene(SimpleScene* scene, Camera* camera, RendererConfiguration* quality)
{
    glClearColor(0, 0, 0, 1);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    OpenGL4BackgroundRenderer::draw(scene->getActiveBackground());
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    java::ArrayList<Light*>& lights = scene->getLights();
    java::ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();
    for ( long int i = 0; i < bodies.size(); i++ ) {
        SimpleBody* body = bodies.get(i);
        OpenGL4GeometryRenderer::draw(body->getGeometry(), camera, &lights, body->getMaterial(), quality,
            dynamic_cast<RGBImageUncompressed*>(body->getTexture()), body->getNormalMapRgb(),
            body->getTransformationMatrix());
    }
    glFinish();
}

/**
Compares `image` with the image of `referenceFileName`, channel by channel.
@return true when both have the same size and at most `toleratedPixels`
pixels have a channel that differs by more than `tolerance`
*/
static bool matchesReference(RGBImageUncompressed* image, const java::String& referenceFileName, int tolerance,
    int toleratedPixels)
{
    RGBImageUncompressed* reference = 0;
    try {
        reference = ImagePersistence::importRGB(java::File(referenceFileName));
    }
    catch (const java::Exception& e) {
        fprintf(stderr, "Error reading the reference %s: %s\n", referenceFileName.c_str(), e.getMessage().c_str());
        std::exit(EXIT_CODE_IMAGE_ERROR);
    }
    if ( reference == 0 ) {
        fprintf(stderr, "Error reading the reference %s\n", referenceFileName.c_str());
        std::exit(EXIT_CODE_IMAGE_ERROR);
    }
    if ( reference->getXSize() != image->getXSize() || reference->getYSize() != image->getYSize() ) {
        printf("Reference %s: size %dx%d, the image is %dx%d\n", referenceFileName.c_str(),
            reference->getXSize(), reference->getYSize(), image->getXSize(), image->getYSize());
        delete reference;
        return false;
    }
    long long differentPixels = 0;
    int maximumDifference = 0;
    RGBPixel expected;
    RGBPixel actual;
    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            reference->getPixelRgb(x, y, &expected);
            image->getPixelRgb(x, y, &actual);
            int differences[3] = {
                (int)(unsigned char)expected.getR() - (int)(unsigned char)actual.getR(),
                (int)(unsigned char)expected.getG() - (int)(unsigned char)actual.getG(),
                (int)(unsigned char)expected.getB() - (int)(unsigned char)actual.getB()
            };
            bool different = false;
            for ( int i = 0; i < 3; i++ ) {
                int difference = differences[i] < 0 ? -differences[i] : differences[i];
                if ( difference > tolerance ) different = true;
                if ( difference > maximumDifference ) maximumDifference = difference;
            }
            if ( different ) differentPixels++;
        }
    }
    delete reference;
    printf("Reference %s: %lld of %lld pixels differ by more than %d (maximum channel difference %d, "
        "%d pixels tolerated)\n", referenceFileName.c_str(), differentPixels,
        (long long)image->getXSize() * image->getYSize(), tolerance, maximumDifference, toleratedPixels);
    return differentPixels <= toleratedPixels;
}

static bool exportImage(const java::String& fileName, RGBImageUncompressed* image)
{
    java::File file(fileName.c_str());
    java::String lower = fileName.toLowerCase();
    printf("Exporting result image to file \"%s\"\n", fileName.c_str());
    if ( lower.endsWith(".png") ) return ImagePersistence::exportPNG(file, image);
    if ( lower.endsWith(".jpg") || lower.endsWith(".jpeg") ) return ImagePersistence::exportJPEG(file, image);
    return ImagePersistence::exportPPM(file, image);
}

int main(int argc, char** argv)
{
    java::ArrayList<java::String> args;
    for ( int i = 1; i < argc; i++ ) {
        args.add(argv[i]);
    }
    OfflineRasterizationOptions options;
    CommandLineParser parser("OfflineRasterizationExample", "[options] [SCENE.ray]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(args);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;
    }
    options.takeOperands(result);

    SimpleScene scene;
    printf("Loading scene from %s: \n", options.getSceneFile().c_str());
    try {
        ReaderMitScene reader;
        reader.importEnvironment(options.getSceneFile().c_str(), &scene);
    }
    catch (const java::Exception& e) {
        fprintf(stderr, "Error reading %s: %s\n", options.getSceneFile().c_str(), e.getMessage().c_str());
        fprintf(stderr, "There are scene samples on %s\n", SCENE_SAMPLES_PATH);
        return EXIT_CODE_READ_ERROR;
    }
    Camera* camera = scene.getActiveCamera();
    int width = (int)camera->getViewportXSize();
    int height = (int)camera->getViewportYSize();

    RendererConfiguration quality;
    optimizeRendererConfigurationForScene(&scene, &quality);
    quality.setIndirectIlluminationModels(options.getIndirectIlluminationModels());

    if ( !glfwInit() ) {
        fprintf(stderr, "An X or Wayland display is required (on Linux, use xvfb-run)\n");
        return EXIT_CODE_OPENGL_ERROR;
    }
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    GLFWwindow* window = glfwCreateWindow(64, 64, "OfflineRasterizationExample", 0, 0);
    if ( window == 0 ) {
        fprintf(stderr, "OpenGL 4.1 core is unavailable\n");
        glfwTerminate();
        return EXIT_CODE_OPENGL_ERROR;
    }
    glfwMakeContextCurrent(window);
    OffscreenFramebuffer framebuffer;
    if ( !OpenGL4Loader::load(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)) ||
         !framebuffer.create(width, height) ) {
        fprintf(stderr, "Error creating the %dx%d offscreen framebuffer\n", width, height);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_CODE_OPENGL_ERROR;
    }
    printf("OpenGL renderer: %s\n", (const char*)glGetString(GL_RENDERER));

    glViewport(0, 0, width, height);
    drawScene(&scene, camera, &quality);
    RGBImageUncompressed image;
    image.init(width, height);
    readPixels(&image);

    OpenGL4GeometryRenderer::dispose();
    OpenGL4RendererConfigurationShaderSelector::dispose();
    OpenGL4ImageRenderer::dispose();
    framebuffer.dispose();
    glfwDestroyWindow(window);
    glfwTerminate();

    if ( options.shouldSave() && !exportImage(options.getOutputFile(), &image) ) {
        fprintf(stderr, "Error saving output image!\n");
        return EXIT_CODE_IMAGE_ERROR;
    }
    if ( !options.getReferenceFile().isEmpty() &&
         !matchesReference(&image, options.getReferenceFile(), options.getTolerance(),
             options.getToleratedPixels()) ) {
        return EXIT_CODE_REFERENCE_MISMATCH;
    }
    return 0;
}
