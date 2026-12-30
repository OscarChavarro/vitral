//= References:                                                             =
//= [FUNK2003], Funkhouser, Thomas.  Min, Patrick. Kazhdan, Michael. Chen,  =
//=     Joyce. Halderman, Alex. Dobkin, David. Jacobs, David. "A Search     =
//=     Engine for 3D Models", ACM Transactions on Graphics, Vol 22. No1.   =
//=     January 2003. Pp. 83-105                                            =

package vsdk.framework.shapeMatching;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

// VSDK Classes
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.media.image.NormalMap;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.scene.SimpleBodyGroup;
import vsdk.toolkit.render.jogl.Jogl2ZBufferRenderer;
import vsdk.toolkit.render.jogl.Jogl2SimpleBodyGroupRenderer;
import vsdk.toolkit.render.jogl.Jogl2CameraRenderer;
import vsdk.framework.Component;

public class Jogl2ProjectedViewRenderer extends Component {
    private Image image;
    private SimpleBodyGroup bodies;
    private RendererConfiguration quality;
    private Camera camera;
    private int side = 0;
    private boolean isTransparent;
    private int xSize;
    private int ySize;

    public Jogl2ProjectedViewRenderer(int xSize, int ySize, boolean transparent) {
        bodies = null;
        quality = new RendererConfiguration();
        quality.setWires(false);
        quality.setSurfaces(true);
        camera = new Camera();
        camera.setFov(90);
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.setNearPlaneDistance(2);
        camera.setFarPlaneDistance(20);
        isTransparent = transparent;
        this.xSize = xSize;
        this.ySize = ySize;
    }

    /**
    Given a body set and a cameraConfig, current method sets bodies and camera
    to build a small virtual 3D scene to match with one neccesary to construct
    a projected image, as decribed in [FUNK2003].5, and figure [FUNK2003].8.
    Note that `cameraConfig` has the following posible values:
      - 1   Front side view (from -Y axis)
      - 2   Lateral side view (from -X axis)
      - 3   Top side view (from -Z axis)
      - 4   Corner view from -X -Y Z direction
      - 5   Corner view from  X -Y Z direction
      - 6   Corner view from  X  Y Z direction
      - 7   Corner view from -X  Y Z direction
      - 8   Tilt view edge +Y on plane -Z
      - 9   Tilt view edge -X on plane -Z
      - 10  Tilt view edge -Y on plane -Z
      - 11  Tilt view edge +X on plane -Z
      - 12  Tilt view edge +X on plane -Y
      - 13  Tilt view edge +X on plane Y
    */
    public void configureScene(SimpleBodyGroup center, int cameraConfig)
    {
        side = cameraConfig;
        bodies = center;
        Vector3Dd position = new Vector3Dd(0, 0, 0);
        Matrix4x4d R = new Matrix4x4d();
        double cornerAngle;

        Vector3Dd down = new Vector3Dd(0, 0, -1);
        Vector3Dd cornerReference = new Vector3Dd(10, 10, -10);
        cornerReference = cornerReference.normalized();
        cornerAngle = (Math.PI/2-(Math.acos(down.dotProduct(cornerReference))));
        switch( cameraConfig ) {
          case 1:
            position = new Vector3Dd(0, -10, 0);
            R = R.eulerAnglesRotation(Math.toRadians(90), 0, 0);
            break;
          case 2:
            position = new Vector3Dd(-10, 0, 0);
            break;
          case 3:
            position = new Vector3Dd(0, 0, -10);
            R = R.eulerAnglesRotation(Math.toRadians(-90), Math.toRadians(90), 0);
            break;
          case 4:
            position = new Vector3Dd(-10, -10, 10);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(45), -cornerAngle, 0);
            break;
          case 5:
            position = new Vector3Dd(10, -10, 10);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(135), -cornerAngle, 0);
            break;
          case 6:
            position = new Vector3Dd(10, 10, 10);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(-135), -cornerAngle, 0);
            break;
          case 7:
            position = new Vector3Dd(-10, 10, 10);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(-45), -cornerAngle, 0);
            break;
          case 8:
            position = new Vector3Dd(0, 10, -10);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(-90), Math.toRadians(45), 0);
            break;
          case 9:
            position = new Vector3Dd(-10, 0, -10);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(0), Math.toRadians(45), 0);
            break;
          case 10:
            position = new Vector3Dd(0, -10, -10);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(90), Math.toRadians(45), 0);
            break;
          case 11:
            position = new Vector3Dd(10, 0, -10);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(180), Math.toRadians(45), 0);
            break;
          case 12:
            position = new Vector3Dd(10, -10, 0);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(135), 0, 0);
            break;
          case 13:
            position = new Vector3Dd(10, 10, 0);
            position = position.normalized();
            position = position.multiply(10);
            R = R.eulerAnglesRotation(Math.toRadians(180+45), 0, 0);
            break;
          default:
            break;
        }
        camera.setPosition(position);
        camera.setRotation(R);
    }

    public void draw(GL2 gl) {
        gl.glViewport(0, 0, xSize, ySize);

        //-----------------------------------------------------------------
        gl.glClearColor(0.5f, 0.5f, 0.9f, 1);
        gl.glClear(GL.GL_COLOR_BUFFER_BIT);
        gl.glClear(GL.GL_DEPTH_BUFFER_BIT);

        gl.glEnable(GL.GL_DEPTH_TEST);
        Jogl2CameraRenderer.activate(gl, camera);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glLoadIdentity();

        if ( bodies == null ) {
            gl.glColor3d(1, 1, 1); 
            gl.glBegin(GL.GL_LINES);
                gl.glVertex3d(0, 0, 0);
                gl.glVertex3d(0.5, 0.5, 0);
            gl.glEnd();
        }
        else {
            Jogl2SimpleBodyGroupRenderer.draw(gl, bodies, camera, quality);

            // Debug code to check correct posing to unit sphere
/*
            vsdk.toolkit.environment.geometry.volume.Sphere sphere = new vsdk.toolkit.environment.geometry.volume.Sphere(1);
            RendererConfiguration quality2;
            quality2 = new RendererConfiguration();
            quality2.setWires(true);
            quality2.setSurfaces(false);
            Jogl2SphereRenderer.draw(gl, sphere, camera, quality2);
*/
        }

        gl.glFlush();

        //- Obtain ZBuffer ------------------------------------------------
        IndexedColorImageUncompressed zbuffer;
        NormalMap nm;
        zbuffer = Jogl2ZBufferRenderer.importJOGLZBuffer(gl).exportIndexedColorImage();

        //- Erase internal details: keep just the depth frontier border ---
        int x, y;
        int val;
        for ( x = 0; x < zbuffer.getXSize(); x++ ) {
            for ( y = 0; y < zbuffer.getYSize(); y++ ) {
                val = zbuffer.getPixel(x, y);
                if ( val < 255 ) {
                    zbuffer.putPixel(x, y, (byte)0);
                }
                else {
                    zbuffer.putPixel(x, y, (byte)255);
                }

            }
        }

        //- Get contourns from depth buffer's gradient --------------------
        nm = new NormalMap();
        nm.importBumpMap(zbuffer, new Vector3Dd(1, 1, 0.1));

        if ( isTransparent ) {
            image = nm.exportToRgbaImageGradient();
          }
          else {
            image = nm.exportToRgbImageGradient();
        }

        //- Calculate borders (contourns) ---------------------------------
        if ( isTransparent ) {
            image = nm.exportToRgbaImageGradient();
          }
          else {
            image = nm.exportToRgbImageGradient();
        }

        //- Debug code (disabled) -----------------------------------------
        //image=Jogl2RGBImageUncompressedRenderer.getImageJOGL(gl);
        //vsdk.toolkit.io.image.ImagePersistence.exportJPG(new java.io.File("./output" + side + ".jpg"), image);
    }

    public Image getImage() {
        return image;
    }
}
