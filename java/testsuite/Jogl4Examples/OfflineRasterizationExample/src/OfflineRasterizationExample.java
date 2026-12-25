// Java classes
import java.io.File;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.Locale;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL4;
import com.jogamp.opengl.GLAutoDrawable;
import com.jogamp.opengl.GLCapabilities;
import com.jogamp.opengl.GLDrawableFactory;
import com.jogamp.opengl.GLEventListener;
import com.jogamp.opengl.GLException;
import com.jogamp.opengl.GLOffscreenAutoDrawable;
import com.jogamp.opengl.GLProfile;

// Vitral classes
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.geometry.mit.ReaderMitScene;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.render.jogl.Jogl4BackgroundRenderer;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;
import vsdk.toolkit.render.jogl.Jogl4RendererConfigurationShaderSelector;

/**
Rasterizes an MIT scene with the JOGL 4 renderers into an offscreen
framebuffer and writes the image, so the GPU pipeline can be checked without
a window. Port of `cpp/testsuite/OpenGL4Examples/OfflineRasterizationExample`.
*/
public class OfflineRasterizationExample
{
    private static final String SCENE_SAMPLES_PATH = "../../../../etc/geometry/mitscenes/";
    private static final int EXIT_CODE_READ_ERROR = -1;
    private static final int EXIT_CODE_IMAGE_ERROR = 1;
    private static final int EXIT_CODE_REFERENCE_MISMATCH = 2;
    private static final int EXIT_CODE_OPENGL_ERROR = 3;

    /**
    The same choices of RaytracingOfflineExample: textures when the scene has
    them, and Phong shading (which applies the bump map) when it has normal maps
    */
    private static void optimizeRendererConfigurationForScene(
        SimpleScene scene,
        RendererConfiguration rendererConfiguration)
    {
        boolean hasTextures = false;
        boolean hasNormalMaps = false;
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();

        for ( int i = 0; i < bodies.size(); i++ ) {
            SimpleBody body = bodies.get(i);
            if ( body.getTexture() != null ) {
                hasTextures = true;
            }
            if ( body.getNormalMap() != null ) {
                hasNormalMaps = true;
            }
        }
        rendererConfiguration.setTexture(hasTextures);
        rendererConfiguration.setBumpMap(hasNormalMaps);
        if ( hasNormalMaps ) {
            rendererConfiguration.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
        }
    }

    /**
    A framebuffer object with a color and a depth buffer of the size of the image
    */
    private static final class OffscreenFramebuffer
    {
        private int framebuffer;
        private int colorBuffer;
        private int depthBuffer;

        boolean create(GL4 gl, int width, int height)
        {
            int[] name = new int[1];
            gl.glGenFramebuffers(1, name, 0);
            framebuffer = name[0];
            gl.glBindFramebuffer(GL.GL_FRAMEBUFFER, framebuffer);
            gl.glGenRenderbuffers(1, name, 0);
            colorBuffer = name[0];
            gl.glBindRenderbuffer(GL.GL_RENDERBUFFER, colorBuffer);
            gl.glRenderbufferStorage(GL.GL_RENDERBUFFER, GL.GL_RGBA8, width, height);
            gl.glFramebufferRenderbuffer(GL.GL_FRAMEBUFFER, GL.GL_COLOR_ATTACHMENT0, GL.GL_RENDERBUFFER,
                colorBuffer);
            gl.glGenRenderbuffers(1, name, 0);
            depthBuffer = name[0];
            gl.glBindRenderbuffer(GL.GL_RENDERBUFFER, depthBuffer);
            gl.glRenderbufferStorage(GL.GL_RENDERBUFFER, GL.GL_DEPTH_COMPONENT24, width, height);
            gl.glFramebufferRenderbuffer(GL.GL_FRAMEBUFFER, GL.GL_DEPTH_ATTACHMENT, GL.GL_RENDERBUFFER,
                depthBuffer);
            return gl.glCheckFramebufferStatus(GL.GL_FRAMEBUFFER) == GL.GL_FRAMEBUFFER_COMPLETE;
        }

        void dispose(GL4 gl)
        {
            gl.glBindFramebuffer(GL.GL_FRAMEBUFFER, 0);
            if ( colorBuffer != 0 ) {
                gl.glDeleteRenderbuffers(1, new int[] {colorBuffer}, 0);
            }
            if ( depthBuffer != 0 ) {
                gl.glDeleteRenderbuffers(1, new int[] {depthBuffer}, 0);
            }
            if ( framebuffer != 0 ) {
                gl.glDeleteFramebuffers(1, new int[] {framebuffer}, 0);
            }
            colorBuffer = 0;
            depthBuffer = 0;
            framebuffer = 0;
        }
    }

    /**
    Fills `image` with the pixels of the current framebuffer, top row first
    */
    private static void readPixels(GL4 gl, RGBImageUncompressed image)
    {
        int width = image.getXSize();
        int height = image.getYSize();
        ByteBuffer bytes = ByteBuffer.allocateDirect(width * height * 3);
        gl.glPixelStorei(GL.GL_PACK_ALIGNMENT, 1);
        gl.glReadPixels(0, 0, width, height, GL.GL_RGB, GL.GL_UNSIGNED_BYTE, bytes);
        int position = 0;
        for ( int y = height - 1; y >= 0; y-- ) {
            for ( int x = 0; x < width; x++ ) {
                image.putPixel(x, y, bytes.get(position), bytes.get(position + 1), bytes.get(position + 2));
                position += 3;
            }
        }
    }

    private static void drawScene(GL4 gl, SimpleScene scene, Camera camera, RendererConfiguration quality)
    {
        gl.glClearColor(0, 0, 0, 1);
        gl.glClearDepth(1.0);
        gl.glClear(GL.GL_COLOR_BUFFER_BIT | GL.GL_DEPTH_BUFFER_BIT);
        Jogl4BackgroundRenderer.draw(gl, scene.getActiveBackground());
        gl.glEnable(GL.GL_DEPTH_TEST);
        gl.glDepthMask(true);
        ArrayList<Light> lights = scene.getLights();
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        for ( int i = 0; i < bodies.size(); i++ ) {
            SimpleBody body = bodies.get(i);
            RGBImageUncompressed texture =
                body.getTexture() instanceof RGBImageUncompressed rgb ? rgb : null;
            Jogl4GeometryRenderer.draw(gl, body.getGeometry(), camera, lights, body.getMaterial(), quality,
                texture, body.getNormalMapRgb(), body.getTransformationMatrix());
        }
        gl.glFinish();
    }

    /**
    Compares `image` with the image of `referenceFileName`, channel by channel.
    @return true when both have the same size and at most `toleratedPixels`
    pixels have a channel that differs by more than `tolerance`
    */
    private static boolean matchesReference(RGBImageUncompressed image, String referenceFileName, int tolerance,
        int toleratedPixels)
    {
        RGBImageUncompressed reference = null;
        try {
            reference = ImagePersistence.importRGB(new File(referenceFileName));
        }
        catch ( Exception e ) {
            System.err.println("Error reading the reference " + referenceFileName + ": " + e.getMessage());
            System.exit(EXIT_CODE_IMAGE_ERROR);
        }
        if ( reference == null ) {
            System.err.println("Error reading the reference " + referenceFileName);
            System.exit(EXIT_CODE_IMAGE_ERROR);
        }
        if ( reference.getXSize() != image.getXSize() || reference.getYSize() != image.getYSize() ) {
            System.out.println("Reference " + referenceFileName + ": size " + reference.getXSize() + "x" +
                reference.getYSize() + ", the image is " + image.getXSize() + "x" + image.getYSize());
            return false;
        }
        long differentPixels = 0;
        int maximumDifference = 0;
        RGBPixel expected = new RGBPixel();
        RGBPixel actual = new RGBPixel();
        for ( int y = 0; y < image.getYSize(); y++ ) {
            for ( int x = 0; x < image.getXSize(); x++ ) {
                reference.getPixelRgb(x, y, expected);
                image.getPixelRgb(x, y, actual);
                int[] differences = {
                    Byte.toUnsignedInt(expected.getR()) - Byte.toUnsignedInt(actual.getR()),
                    Byte.toUnsignedInt(expected.getG()) - Byte.toUnsignedInt(actual.getG()),
                    Byte.toUnsignedInt(expected.getB()) - Byte.toUnsignedInt(actual.getB())
                };
                boolean different = false;
                for ( int i = 0; i < 3; i++ ) {
                    int difference = differences[i] < 0 ? -differences[i] : differences[i];
                    if ( difference > tolerance ) {
                        different = true;
                    }
                    if ( difference > maximumDifference ) {
                        maximumDifference = difference;
                    }
                }
                if ( different ) {
                    differentPixels++;
                }
            }
        }
        System.out.println("Reference " + referenceFileName + ": " + differentPixels + " of " +
            ((long)image.getXSize() * image.getYSize()) + " pixels differ by more than " + tolerance +
            " (maximum channel difference " + maximumDifference + ", " + toleratedPixels + " pixels tolerated)");
        return differentPixels <= toleratedPixels;
    }

    private static boolean exportImage(String fileName, RGBImageUncompressed image)
    {
        File file = new File(fileName);
        String lower = fileName.toLowerCase(Locale.ROOT);
        System.out.println("Exporting result image to file \"" + fileName + "\"");
        if ( lower.endsWith(".png") ) {
            ImagePersistence.exportPNG(file, image);
            return true;
        }
        if ( lower.endsWith(".jpg") || lower.endsWith(".jpeg") ) {
            return ImagePersistence.exportJPG(file, image);
        }
        return ImagePersistence.exportPPM(file, image);
    }

    /**
    Draws the scene in the offscreen framebuffer of the context and reads it
    */
    private static final class RasterizationListener implements GLEventListener
    {
        private final SimpleScene scene;
        private final Camera camera;
        private final RendererConfiguration quality;
        private final RGBImageUncompressed image;
        private boolean rendered;

        RasterizationListener(
            SimpleScene scene,
            Camera camera,
            RendererConfiguration quality,
            RGBImageUncompressed image)
        {
            this.scene = scene;
            this.camera = camera;
            this.quality = quality;
            this.image = image;
            this.rendered = false;
        }

        @Override
        public void init(GLAutoDrawable drawable)
        {
        }

        @Override
        public void display(GLAutoDrawable drawable)
        {
            GL4 gl = drawable.getGL().getGL4();
            int width = image.getXSize();
            int height = image.getYSize();
            OffscreenFramebuffer framebuffer = new OffscreenFramebuffer();
            if ( !framebuffer.create(gl, width, height) ) {
                System.err.println("Error creating the " + width + "x" + height + " offscreen framebuffer");
                framebuffer.dispose(gl);
                return;
            }
            System.out.println("OpenGL renderer: " + gl.glGetString(GL.GL_RENDERER));

            gl.glViewport(0, 0, width, height);
            drawScene(gl, scene, camera, quality);
            readPixels(gl, image);

            Jogl4GeometryRenderer.dispose(gl);
            Jogl4RendererConfigurationShaderSelector.dispose(gl);
            Jogl4ImageRenderer.dispose(gl);
            framebuffer.dispose(gl);
            rendered = true;
        }

        @Override
        public void dispose(GLAutoDrawable drawable)
        {
        }

        @Override
        public void reshape(GLAutoDrawable drawable, int x, int y, int width, int height)
        {
        }

        boolean isRendered()
        {
            return rendered;
        }
    }

    public static void main(String[] args)
    {
        OfflineRasterizationOptions options = new OfflineRasterizationOptions();
        CommandLineParser parser = new CommandLineParser("OfflineRasterizationExample", "[options] [SCENE.ray]");
        options.configure(parser);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }
        options.takeOperands(result);

        SimpleScene scene = new SimpleScene();
        System.out.println("Loading scene from " + options.getSceneFile() + ": ");
        try {
            ReaderMitScene reader = new ReaderMitScene();
            reader.importEnvironment(options.getSceneFile(), scene);
        }
        catch ( Exception e ) {
            System.err.println("Error reading " + options.getSceneFile() + ": " + e.getMessage());
            System.err.println("There are scene samples on " + SCENE_SAMPLES_PATH);
            System.exit(EXIT_CODE_READ_ERROR);
        }
        Camera camera = scene.getActiveCamera();
        int width = (int)camera.getViewportXSize();
        int height = (int)camera.getViewportYSize();

        RendererConfiguration quality = new RendererConfiguration();
        optimizeRendererConfigurationForScene(scene, quality);
        quality.setIndirectIlluminationModels(options.getIndirectIlluminationModels());

        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(width, height);
        RasterizationListener listener = new RasterizationListener(scene, camera, quality, image);
        try {
            GLProfile profile = GLProfile.get(GLProfile.GL4);
            GLCapabilities capabilities = new GLCapabilities(profile);
            capabilities.setDoubleBuffered(false);
            GLOffscreenAutoDrawable drawable = GLDrawableFactory.getFactory(profile)
                .createOffscreenAutoDrawable(null, capabilities, null, 64, 64);
            drawable.addGLEventListener(listener);
            drawable.display();
            drawable.destroy();
        }
        catch ( GLException e ) {
            System.err.println("OpenGL 4 is unavailable (on Linux without a display, use xvfb-run): " +
                e.getMessage());
            System.exit(EXIT_CODE_OPENGL_ERROR);
        }
        if ( !listener.isRendered() ) {
            System.exit(EXIT_CODE_OPENGL_ERROR);
        }

        if ( options.shouldSave() && !exportImage(options.getOutputFile(), image) ) {
            System.err.println("Error saving output image!");
            System.exit(EXIT_CODE_IMAGE_ERROR);
        }
        if ( !options.getReferenceFile().isEmpty() &&
             !matchesReference(image, options.getReferenceFile(), options.getTolerance(),
                 options.getToleratedPixels()) ) {
            System.exit(EXIT_CODE_REFERENCE_MISMATCH);
        }
        System.exit(0);
    }
}
