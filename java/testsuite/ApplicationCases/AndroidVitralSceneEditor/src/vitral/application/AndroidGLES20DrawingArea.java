package vitral.application;

// Java basic classes
import java.io.File;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Set;

// Android classes: misc
import android.content.Context;
import android.os.SystemClock;

// Android classes: OpenGL ES 2.0
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;
import android.opengl.GLES20;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;
import android.view.View;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.media.image.NormalMap;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.geometry.Box;
import vsdk.toolkit.environment.geometry.Cone;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.gui.AndroidSystem;
import vsdk.toolkit.gui.camera.CameraControllerAquynza;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.render.androidgles20.AndroidGLES20MaterialRenderer;
import vsdk.toolkit.render.androidgles20.AndroidGLES20ImageRenderer;
import vsdk.toolkit.render.androidgles20.AndroidGLES20SphereRenderer;
import vsdk.toolkit.render.androidgles20.AndroidGLES20Renderer;
import vsdk.toolkit.environment.light.PointLight;

/**
The Drawing Area is the main Vitral application element responsible for managing
the view on the model-view-controller design pattern. Each rendering technology
used to implement a drawing area must define a class, in this case, this class
is used on Android devices, using OpenGL ES 2.0.

This class is supposed to receive the main OpenGL ES 2.0 drawing events such as
draw and resize-reshape, but should act only as a facade structural design 
pattern, and delegate most of the application functionality to other application 
classes, using the chain of responsibility behavioral design pattern.
*/
public class AndroidGLES20DrawingArea extends AndroidGLES20Renderer 
implements GLSurfaceView.Renderer, View.OnTouchListener {

    // Android application elements
    private final Context androidApplicationContext;

    // Vitral model
    private Scene scene;
    private RendererConfiguration rendererConfiguration;
    private SimpleMaterial material;
    private SimpleScene preloadedCow;
    private SimpleScene preloadedMug;
    private RGBImageUncompressed texture;
    private RGBImageUncompressed raytracingImage;
    private RGBImageUncompressed testImage;
    private IndexedColorImageUncompressed bumpmap;
    private NormalMap normalMap;
    private boolean highResSphere = false;
    private boolean withReferenceSquare = false;
    private boolean doRaytrace = false;
    private boolean withHudReport = true;
    private double firstLightRadius = 2.0;
    private int numberOfAffectedObjectsOnScene = 1;

    // Animation control
    private int frameCount;
    private boolean withObjectRotation = false;
    private boolean withLightRotation = false;
    private boolean firstTimer = true;
    private boolean displayListsCompiled = false;

    // Hud & statistics
    private HashMap<String, TimeReport>timers;
    private HashMap<String, RGBAImageUncompressed>characterSprites;

    // Interaction
    private int interaction;
    private int mouseMovementsFromLastDown;
    private CameraControllerAquynza cameraController;
    
    // Graphic design
    private int fontSize = 16;
    
    public AndroidGLES20DrawingArea(Context context) {
        androidApplicationContext = context;

        createModel();
    }

    public RendererConfiguration getRendererConfiguration()
    {
        return rendererConfiguration;
    }

    public Camera getCamera()
    {
        return getScene().getCamera();
    } 

    public void toggleObjectRotation()
    {
        withObjectRotation = !withObjectRotation;
    }

    public void toggleLightRotation()
    {
        withLightRotation = !withLightRotation;
    }

    public void toggleReferenceSquare()
    {
        withReferenceSquare = !withReferenceSquare;
    }

    /**
    Add a thing in the current Vitral scene with given geometry and scale factor
    with identity rotation and position at the origin.
    @param g
    @param scale
    */
    public void addThing(Geometry g, Vector3Dd scale)
    {
        SimpleBody b;
        
        b = new SimpleBody();
        b.setPosition(new Vector3Dd(0, 0, 0));
        b.setRotation(new Matrix4x4d());
        b.setMaterial(material);
        b.setScale(scale);
        b.setGeometry(g);
        b.setTexture(texture);
        
        scene.getScene().getSimpleBodies().add(0, b);
    }
    
    public void selectObject(int o)
    {
        frameCount = 0;
        
        int i;

        for ( i = 0; 
              i < numberOfAffectedObjectsOnScene &&
              scene.getScene().getSimpleBodies().size() > 0;
              i++ ) {
            scene.getScene().getSimpleBodies().remove(0);
        }
       
        Box box;
        Cone cone;
        Sphere sphere;
        numberOfAffectedObjectsOnScene = 1;
        Matrix4x4d R;

        switch ( o ) {
          case 1: default:
            highResSphere = false;
            sphere = new Sphere(1.0);
            addThing(sphere, new Vector3Dd(1, 1, 1));
            break;
          case 2:
            highResSphere = true;
            sphere = new Sphere(1.0);
            addThing(sphere, new Vector3Dd(1, 1, 1));
            break;
          case 3:
            box = new Box(1.0, 1.0, 1.0);
            addThing(box, new Vector3Dd(1, 1, 1));
            break;
          case 4:
            cone = new Cone(1.0, 1.0, 2.0);
            addThing(cone, new Vector3Dd(1, 1, 1));
            break;
          case 5:
            if ( preloadedMug == null ) {
                preloadedMug = 
                        loadExternalSceneFile("/storage/extSdCard/mug.ply");
            }
            R = new Matrix4x4d();
            R = R.axisRotation(Math.toRadians(90), 1, 0, 0);
            activateSubScene(preloadedMug, R, new Vector3Dd(20, 20, 20));
            break;
          case 6:
            if ( preloadedCow == null ) {
                preloadedCow = 
                        loadExternalSceneFile("/storage/extSdCard/cow.obj");
            }
            R = new Matrix4x4d();
            activateSubScene(preloadedCow, R, new Vector3Dd(0.3, 0.3, 0.3));
            break;
        }

        resetTimers();
    }

    private void activateSubScene(SimpleScene source, Matrix4x4d R, Vector3Dd scale) {
        int i;
        for ( i = 0; i < source.getSimpleBodies().size();
                i++ ) {
            SimpleBody b = source.getSimpleBodies().get(i);
            b.setScale(scale);
            //Matrix4x4d orig = b.getRotation();
            //Matrix4x4d modified = orig.multiply(R);
            b.setRotation(R);
            scene.getScene().getSimpleBodies().add(b);
        }
        numberOfAffectedObjectsOnScene =
                source.getSimpleBodies().size();
    }

    private SimpleScene loadExternalSceneFile(String filename)
    {
        File meshFile;

        meshFile = new File(filename);
        SimpleScene localScene;
        localScene = new SimpleScene();
        
        try {
            EnvironmentPersistence.importEnvironment(meshFile, localScene);
          }
          catch ( Exception e ) {
            Logger.reportMessageWithException(this, VSDK.FATAL_ERROR, 
                "loadExternalSceneFile", "Error loading file " + filename, e);
        }
        return localScene;
    }

    public void prepareLights(int n)
    {
        Light l;
        double p[] = {
            0, -firstLightRadius, 0, 0.8, 0.8, 0.8,
            1, -1, 1, 0, 1, 0,
            -0.6, -2, 2, 0, 0, 1};

        ArrayList<Light> list = getScene().getScene().getLights();
        while ( !list.isEmpty() ) {
            list.remove(0);
        }

        if ( n > 3 ) {
            n = 3;
        }

        int i;
        for ( i = 0; i < n; i++ ) {
            l = new PointLight(
                new Vector3Dd(p[6*(i%3)+0], p[6*(i%3)+1], p[6*(i%3)+2]),
                new ColorRgb(p[6*(i%3)+3], p[6*(i%3)+4], p[6*(i%3)+5]));
            list.add(l);
        }
    }

    private HashMap<String, TimeReport> createTimers()
    {
        timers = new HashMap<String, TimeReport>();
        //timers.put("TOTAL_FRAME", new TimeReport("TOTAL_FRAME"));
        timers.put("03_HUD", new TimeReport("03_HUD"));
        timers.put("02_GEOMETRY", new TimeReport("02_GEOMETRY"));
        timers.put("01_STARTUP", new TimeReport("01_STARTUP"));
        return timers;
    }

    private void createModel()
    {
        //-----------------------------------------------------------------
        timers = createTimers();
        timers.get("01_STARTUP").start();

        //-----------------------------------------------------------------
        scene = new Scene();
        raytracingImage = null;
        rendererConfiguration = new RendererConfiguration();
        rendererConfiguration.setPoints(false);
        rendererConfiguration.setWires(false);
        rendererConfiguration.setWireColor(new ColorRgb(1.0, 1.0, 0.0));
        rendererConfiguration.setSurfaces(true);
        rendererConfiguration.setTexture(false);
        rendererConfiguration.setBumpMap(false);
        rendererConfiguration.setUseVertexColors(false);
        rendererConfiguration.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);

        material = new SimpleMaterial();
        material = material.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        material = material.withDiffuse(new ColorRgb(1.0, 1.0, 1.0));
        material = material.withSpecular(new ColorRgb(1.0, 1.0, 1.0));
        material = material.withPhongExponent(20.0);

        prepareLights(1);

        selectObject(1);
        
        characterSprites = new HashMap<String, RGBAImageUncompressed>();
        //fillBitmapFontSprites();

        bumpmap = null;
        normalMap = null;

        preloadedCow = null;
        preloadedMug = null;
        
        //-----------------------------------------------------------------
        //testImage = new RGBImageUncompressed();
        //testImage.init(128, 128);
        //testImage.createTestPattern();

        //-----------------------------------------------------------------
        setInteraction(1);
        mouseMovementsFromLastDown = 0;
        cameraController = new CameraControllerAquynza(getCamera());

        //-----------------------------------------------------------------
        frameCount = 0;
        timers.get("01_STARTUP").stop();
    }

    /**
    This method is used to create font sprites for common used characters.
    Note that application can waste unneeded time loading glyphs that will never
    be used or will seldom used. It is recommended not to use this method and
    instead load each glyph when first needed.
    */
    private void fillBitmapFontSprites() {
        //-----------------------------------------------------------------
        char c;
        String s;
        RGBAImageUncompressed img;

        for ( c = 'a'; c <= 'z'; c++ ) {
            s = "" + c;
            img = AndroidSystem.calculateLabelImage(
                    s, new ColorRgb(1.0, 1.0, 1.0), fontSize);
            characterSprites.put(s, img);
        }

        for ( c = 'A'; c <= 'Z'; c++ ) {
            s = "" + c;
            img = AndroidSystem.calculateLabelImage(
                    s, new ColorRgb(1.0, 1.0, 1.0), fontSize);
            characterSprites.put(s, img);
        }

        for ( c = '0'; c <= '9'; c++ ) {
            s = "" + c;
            img = AndroidSystem.calculateLabelImage(
                    s, new ColorRgb(1.0, 1.0, 1.0), fontSize);
            characterSprites.put(s, img);
        }

        img = AndroidSystem.calculateLabelImage(
                ".", new ColorRgb(1.0, 1.0, 1.0), fontSize);
        characterSprites.put(".", img);

        img = AndroidSystem.calculateLabelImage(
                ",", new ColorRgb(1.0, 1.0, 1.0), fontSize);
        characterSprites.put(",", img);

        img = AndroidSystem.calculateLabelImage(
                " ", new ColorRgb(1.0, 1.0, 1.0), fontSize);
        characterSprites.put(" ", img);

        img = AndroidSystem.calculateLabelImage(
                "_", new ColorRgb(1.0, 1.0, 1.0), fontSize);
        characterSprites.put("_", img);

        img = AndroidSystem.calculateLabelImage(
                ":", new ColorRgb(1.0, 1.0, 1.0), fontSize);
        characterSprites.put(":", img);

        img = AndroidSystem.calculateLabelImage(
                "/", new ColorRgb(1.0, 1.0, 1.0), fontSize);
        characterSprites.put("/", img);
    }

    private void loadBumpmap() {
        //-----------------------------------------------------------------
        try {
            bumpmap =
                    ImagePersistence.importIndexedColor(
                            new File("/storage/extSdCard/earth.bw"));
            normalMap = new NormalMap();
            normalMap.importBumpMap(bumpmap, new Vector3Dd(1, 1, 0.2));
            
            testImage = normalMap.exportToRgbImage();
        }
        catch ( Exception e ) {
            Logger.reportMessageWithException(this, VSDK.FATAL_ERROR,
                    "createModel", "Can not load bumpmap!", e);
        }
        
        System.out.println("XXX: Bumpmap of size " +
                bumpmap.getXSize() + " x " + bumpmap.getYSize());
    }

    public void resetTimers()
    {
        TimeReport tr;
        Set<String> s = timers.keySet();
        for ( String e : s ) {
            tr = timers.get(e);
            tr.reset();
        }
    }

    /**
    Vitral framework for scene render control takes into account several cases:
    error checking, startup screen and actual application screen. Note that
    this method is supposed to be kept simple.
    @param glUnused
    */
    public void onDrawFrame(GL10 glUnused) {
        if ( firstTimer ) {
            firstTimer = false;

            createSecondaryGLES20RenderingThread();
        }

        if ( errorsDetected ) {
            GLES20.glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
            GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT);
            return;
        }
        
        if ( isDisplayListsCompiled() ) {
            drawCurrent3DScene();
        }
        else {
            drawStartupScreen();
        }
        
        frameCount++;
    }

    /**
    This method is called each time a frame is needed and model is not loaded
    from secondary storage to main memory or graphic assets are not yet
    sent to GPU. This method should not depend on complex loading operations
    as is supposed to be shown rapidly to the used, as soon as application is
    loaded. This method is supposed to show an splash screen for application
    startup, with some kind of "wait for application loading" message to
    end user.
    */
    private void drawStartupScreen() {
        Camera c = getCamera();
        GLES20.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT);

        int y;
        
        //- Set up textures -----------------------------------------------
        /*
        if ( startupTexture == null ) {
            InputStream is;

            try {
                is = androidApplicationContext.getResources().openRawResource(
                    R.raw.startuph);
                startupTexture = ImagePersistence.importRGB(is);
            }
            catch ( Exception e ) {
                Logger.reportMessageWithException(this, VSDK.FATAL_ERROR, 
                    "createModel", "Can not load texture!", e);
            }
        }
        */
        
        //---------------------------------------------------------------------
        RendererConfiguration q;
        double fx, fy;
        double dx, dy;

        fx = 2.0;
        fy = 2.0;
        dx = 0.0;
        dy = 0.0;
        
        q = new RendererConfiguration();
        q.setSurfaces(true);
        //q.setTexture(true);
        q.setUseVertexColors(true);
        q.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslated(dx, dy, 0);
        glScaled(fx, fy, 1.0);
        setRendererConfiguration(q);
        GLES20.glActiveTexture(GLES20.GL_TEXTURE0);
        //AndroidGLES20ImageRenderer.activate(startupTexture);
        //setTextureParameters();
        //drawUnitSquare();

        //---------------------------------------------------------------------
        y = 10;
        drawText("Frame: " + frameCount, getCamera(), 10, y);
    }

    /**
    This method controls the rendering of 3d scene on main application
    functionality, as all model elements are loaded from secondary storage to
    main RAM and all graphics assets such as display lists and textures are 
    ready sent to GPU.
    */
    private void drawCurrent3DScene() {
        if ( doRaytrace ) {
            raytrace();
            doRaytrace = false;
        }
        
        if ( frameCount > 1 ) timers.get("02_GEOMETRY").start();

        // Draw background
        GLES20.glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
        GLES20.glClear(GLES20.GL_DEPTH_BUFFER_BIT | GLES20.GL_COLOR_BUFFER_BIT);
        GLES20.glEnable(GLES20.GL_DEPTH_TEST);

        // Tick updates transform
        long time = SystemClock.uptimeMillis() % 8000L;
        float x = 0.0005f * ((int) time);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // Move light around center...
        ArrayList<Light> l = getScene().getScene().getLights();
        if ( withLightRotation && l.size() > 0 ) {
            l.get(0).setPosition(new Vector3Dd(firstLightRadius, 0, 0));
            Matrix4x4d RL = new Matrix4x4d();
            RL = RL.axisRotation(Math.toRadians(-50.0*x), 0, 0, 1);
            Vector3Dd P, PR;
            P = l.get(0).getPosition();
            PR = RL.multiply(P);
            l.get(0).setPosition(PR);
        }

        //-----------------------------------------------------------------
        if ( highResSphere ) {
            AndroidGLES20SphereRenderer.setDefaultSlicesStacks(50, 25);
        }
        else {
            AndroidGLES20SphereRenderer.setDefaultSlicesStacks(20, 10);
        }

        if ( withObjectRotation ) {
            int i;
            
            for ( i = 0; scene.getScene().getSimpleBodies().size() >= 1 &&
                    i < numberOfAffectedObjectsOnScene; i++ ) {
                SimpleBody b = scene.getScene().getSimpleBodies().get(i);
                Matrix4x4d original = b.getRotation();
                Matrix4x4d delta = new Matrix4x4d();
                delta = delta.axisRotation(Math.toRadians(1.0), new Vector3Dd(0, 0, 1));
                b.setRotation(delta.multiply(original));
            }
        }

        glLoadIdentity();
        AndroidGLES20SceneRenderer.draw(getScene(), rendererConfiguration);
        drawNonStandardSceneElements(x);
        
        if ( frameCount > 1 ) timers.get("02_GEOMETRY").stop();
        
        //- Draw HUD elements ---------------------------------------------
        drawHudElements();
    }

    /**
    Draws test elements not relying on standard Vitral Scene rendering
    framework. Current version of method drawCurrent3DScene uses a standard
    Vitral SimpleScene to render test objects. This method is here to render
    additional test elements on a more low level direct OpenGL ES 2.0
    interaction. Currently, only reference square is used. On an actual
    application this kind of rendering control should not be used, in favor of 
    standard Vitral scene construction and rendering.
    */
    private void drawNonStandardSceneElements(float x) {
        //- Prepare rendering environment ---------------------------------
        if ( withReferenceSquare ) {
            setRendererConfiguration(rendererConfiguration);
            AndroidGLES20MaterialRenderer.activate(material);

            // Activate texture image.activate()
            if ( rendererConfiguration.isTextureSet() ) {
                GLES20.glActiveTexture(GLES20.GL_TEXTURE0);
                AndroidGLES20ImageRenderer.activate(texture);
                activateDefaultTextureParameters();
            }

            if ( rendererConfiguration.isBumpMapSet()
                    && (bumpmap == null || normalMap == null) ) {
                loadBumpmap();
            }
            
            if ( rendererConfiguration.isBumpMapSet() ) {
                GLES20.glActiveTexture(GLES20.GL_TEXTURE1);
                AndroidGLES20ImageRenderer.activate(testImage);
                activateDefaultTextureParameters();
            }
        }
        
        //- Render test geometry ------------------------------------------
        if ( withReferenceSquare ) {
            // Set transformation
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
            //glTranslated(-2, 0, 0);
            //if ( withObjectRotation ) {
            //    glRotated(200 * x, 0, 0, 1);
            //}
            glTranslated(x, 0, 0);

            // Draw current geometry
            GLES20.glActiveTexture(GLES20.GL_TEXTURE0);
            AndroidGLES20ImageRenderer.activate(texture);
            activateDefaultTextureParameters();
            
            drawUnitSquare();
        }
    }

    /**
    Creates a secondary OpenGL ES 2.0 rendering thread, with a context shared
    with current thread's OpenGL ES 2.0 context, in an offline surface
    (pbuffer), supposed to fetch rendering assets from model main memory to
    GPU memory. Current operation is non-blocking with respect to current
    thread.
    */
    private void createSecondaryGLES20RenderingThread() {
        AndroidGLES20AssetLoader assetLoaderRunnable;
        Thread assetLoaderThread;
        
        assetLoaderRunnable = new AndroidGLES20AssetLoader(this);
        assetLoaderThread = new Thread(assetLoaderRunnable);
        assetLoaderThread.setName("OpenGLES20AssetLoader");
        assetLoaderThread.start();
    }

    private void drawHudElements() {
        timers.get("03_HUD").start();
        
        if ( withHudReport ) {
            RendererConfiguration q;
            q = new RendererConfiguration();
            q.setSurfaces(true);
            q.setTexture(true);
            q.setUseVertexColors(true);
            q.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
            setRendererConfiguration(q);

            int y = 10;
            drawText("Frame: " + frameCount, getCamera(), 10, y);

            TimeReport tr;
            Set<String> s = timers.keySet();
            for (String e : s) {
                tr = timers.get(e);
                y += 20;
                drawText("" + tr, getCamera(), 10, y);
            }

            if (raytracingImage != null) {
                drawImage(raytracingImage, getCamera(), 10, y + 50);
            }
            
            y += 40;
            drawText("Viewport: (" + 
                    getCamera().getViewportXSize() + ", " + 
                    getCamera().getViewportYSize() + ")", 
                    getCamera(), 10, y);
            
            //AndroidGLES20ImageRenderer.unload(testImage);
        }
        timers.get("03_HUD").stop();
    }

    private void
    drawText(String msg, Camera c, int x0, int y0)
    {
        int x = x0, y = y0;
        int i;
        String key;
        RGBAImageUncompressed img;

        for ( i = 0; i < msg.length(); i++ ) {
            key = "" + msg.charAt(i);
            if ( !characterSprites.containsKey(key) ) {
                img = AndroidSystem.calculateLabelImage(
                    key, new ColorRgb(1.0, 1.0, 1.0), fontSize);
                characterSprites.put(key, img);
            }
            
            if ( characterSprites.containsKey(key) ) {
                img = characterSprites.get(key);
                drawImage(img, c, x, y);
                x += img.getXSize()*2;
            }
        }
    }
 
    public void onSurfaceChanged(GL10 glUnused, int width, int height) {
        GLES20.glViewport(0, 0, width, height);

        if ( errorsDetected ) {
            return;
        }

        getScene().getCamera().updateViewportResize(width, height);
    }

    public void onSurfaceCreated(GL10 glUnused, EGLConfig configUnused) {
        //- Setup shader parameters ---------------------------------------
        init(getAndroidApplicationContext());
    }

    /**
    Creates a rendering from current scene using raytracer. 
    */
    private void raytrace()
    {
        raytracingImage = new RGBImageUncompressed();
        raytracingImage.init(256, 256);
        getScene().raytrace(raytracingImage, rendererConfiguration);
    }
    
    public void requestRaytracer()
    {
        doRaytrace = true;
    }

    /**
    @return the withHudReport
    */
    public boolean isWithHudReport() {
        return withHudReport;
    }

    /**
    @param withHudReport the withHudReport to set
    */
    public void setWithHudReport(boolean withHudReport) {
        this.withHudReport = withHudReport;
    }

    public void toggleHudReport() {
        withHudReport = !withHudReport;
    }

    /**
    @return the displayListsCompiled
    */
    public boolean isDisplayListsCompiled() {
        return displayListsCompiled;
    }

    /**
    @param displayListsCompiled the displayListsCompiled to set
    */
    public void setDisplayListsCompiled(boolean displayListsCompiled) {
        this.displayListsCompiled = displayListsCompiled;
    }

    /**
    @return the androidApplicationContext
    */
    public Context getAndroidApplicationContext() {
        return androidApplicationContext;
    }

    /**
    @return the texture
    */
    public RGBImageUncompressed getTexture() {
        return texture;
    }

    /**
    @param texture the texture to set
    */
    public void setTexture(RGBImageUncompressed texture) {
        this.texture = texture;
    }

    /**
    @return the scene
    */
    public Scene getScene() {
        return scene;
    }
    
    public void clearSceneFromObjects()
    {
        scene.getScene().getSimpleBodies().clear();
    }

    @Override
    public boolean onTouch(View v, MotionEvent e) {
        
        switch ( e.getAction() ) {
          case MotionEvent.ACTION_DOWN:            // one touch: drag
            //System.out.println("one down");
            mouseMovementsFromLastDown = 0;
            break;
          case MotionEvent.ACTION_POINTER_DOWN:    // two touches: zoom
            //System.out.println("two down");
            break;
          case MotionEvent.ACTION_UP:              // no mode
            mouseMovementsFromLastDown++;
            //System.out.println("up");
            break;
          case MotionEvent.ACTION_POINTER_UP:      // no mode
            //System.out.println("upup");
            break;
          case MotionEvent.ACTION_MOVE:            // rotation
            //System.out.println("move");
            mouseMovementsFromLastDown += 10;
            break;
        }

        MouseEvent evsdk = AndroidSystem.android2vsdkEvent(e);

        switch ( interaction ) {
          case 1:
            if ( mouseMovementsFromLastDown > 1 ) { // Drag
                cameraController.processMouseDraggedEvent(evsdk);
            }
            else if ( mouseMovementsFromLastDown == 1 ) { // Click
                getScene().selectObjectWithMouse(evsdk.getX(), evsdk.getY());
            }
            break;

          case 2:
            if ( mouseMovementsFromLastDown > 1 ) { // Drag
                cameraController.processMouseDraggedEvent(evsdk);
            }
            else if ( mouseMovementsFromLastDown == 1 ) { // Click
                getScene().insertSphereWithMouse(evsdk.getX(), evsdk.getY());
            }
            break;

          default:
            return false;
        }

        return true;
    }

    /**
    @param interaction the interaction to set
    */
    public void setInteraction(int interaction) {
        this.interaction = interaction;
    }

    public boolean executeMenuCommand(int id) {
        RendererConfiguration q;
        q = getRendererConfiguration();
        Scene s = getScene();
        SimpleBody b;

        resetTimers();

        switch ( id ) {
          case 0:
            q.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
            break;
          case 1:
            q.setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
            break;
          case 2:
            q.setShadingType(RendererConfiguration.SHADING_TYPE_GOURAUD);
            break;
          case 3:
            q.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
            break;
          case 4:
            q.changeTexture();
            break;
          case 5:
            q.changeBumpMap();
            break;
          case 6:
            q.changePoints();
            break;
          case 7:
            q.changeWires();
            break;
          case 8:
            q.changeSurfaces();
            break;
          case 9:
            q.changeBoundingVolume();
            break;
          case 10:
            q.changeSelectionCorners();
            break;
          case 11:
            q.changeNormals();
            break;
          case 12:
            selectObject(1);
            break;
          case 13:
            selectObject(2);
            break;
          case 14:
            selectObject(3);
            break;
          case 15:
            selectObject(4);
            break;
          case 16:
            selectObject(5);
            break;
          case 28:
            selectObject(6);
            break;
          case 17:
            toggleReferenceSquare();
            break;
          case 18:
            toggleObjectRotation();
            break;
          case 19:
            toggleLightRotation();
            break;
          case 20:
            prepareLights(scene.getScene().getLights().size()+1);
            break;
          case 21:
            getScene().addRandomSphere();
            break;
          case 22:
            for ( int i = 0; i < 10; i++ ) {
                getScene().addRandomSphere();
            }
            break;
          case 23:
            setInteraction(1);
            break;
          case 24:
            setInteraction(2);
            break;
          case 25:
            requestRaytracer();
            break;
          case 26:
            q.setUseVertexColors(!q.getUseVertexColors());
            break;
          case 27:
            toggleHudReport();
            break;
          case 29:
            clearSceneFromObjects();
            break;
        }
        return true;

    }

}
