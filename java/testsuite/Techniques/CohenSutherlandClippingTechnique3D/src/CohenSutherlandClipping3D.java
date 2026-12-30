// Java AWT/Swing classes
import java.awt.BorderLayout;
import java.awt.Dimension;
import java.awt.Component;
import java.awt.event.ActionListener;
import java.awt.event.ActionEvent;
import java.awt.event.KeyEvent;
import java.awt.event.KeyListener;
import java.awt.event.MouseEvent;
import java.awt.event.MouseWheelEvent;
import java.awt.event.MouseListener;
import java.awt.event.MouseWheelListener;
import java.awt.event.MouseMotionListener;
import javax.swing.ButtonGroup;
import javax.swing.JFrame;
import javax.swing.JLabel;
import javax.swing.JButton;
import javax.swing.JMenu;
import javax.swing.JMenuBar;
import javax.swing.JMenuItem;
import javax.swing.JPanel;
import javax.swing.JOptionPane;
import javax.swing.JRadioButton;
import javax.swing.JScrollBar;
import javax.swing.BorderFactory;
import javax.swing.BoxLayout;
import javax.swing.border.EtchedBorder;

// JOGL classes
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.awt.GLCanvas;
import com.jogamp.opengl.GLAutoDrawable;
import com.jogamp.opengl.GLEventListener;

// Vitral classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.camera.CameraController;
import vsdk.toolkit.gui.camera.CameraControllerAquynza;
import vsdk.toolkit.render.jogl.Jogl2CameraRenderer;

public class CohenSutherlandClipping3D implements 
GLEventListener, MouseListener, MouseMotionListener, MouseWheelListener, 
KeyListener
{
    // Application data model
    private Camera camera1;
    private Camera camera2;
    private Camera lastPerspectiveCamera;
    private Vector3Dd point0;
    private Vector3Dd point1;
    private Vector3Dd testVector;

    // Application GUI artifacts
    private ControlPanel controls;
    private JMenuBar menubar;
    private CameraController cameraController;
    private GLCanvas canvas;
    int cameraMode;

    public static final int TOPVIEW = 1;
    public static final int FRONTVIEW = 2;
    public static final int LEFTVIEW = 3;
    public static final int PERSPECTIVEVIEW = 4;

    public CohenSutherlandClipping3D() {
        testVector = new Vector3Dd();
        //-----------------------------------------------------------------
        Matrix4x4d R = new Matrix4x4d();

        R = R.eulerAnglesRotation(Math.toRadians(110), Math.toRadians(-25), 0);
        camera1 = new Camera();
        camera1.setPosition(new Vector3Dd(1.5, -5, 2.5));
        camera1.setRotation(R);
        camera1.setFarPlaneDistance(300);

        camera2 = new Camera();
        camera2.setPosition(new Vector3Dd(0, 0, 1));
        camera2.setNearPlaneDistance(1);
        camera2.setFarPlaneDistance(3);
        camera2.setFov(90);
        R = R.eulerAnglesRotation(Math.toRadians(90), Math.toRadians(-90), 0);
        camera2.setRotation(R);

        //-----------------------------------------------------------------

        cameraController = new CameraControllerAquynza(camera1);

        point0 = new Vector3Dd(0, 0, 0.6);
        point1 = new Vector3Dd(0, 0, -10);
        //point0 = new Vector3Dd(-3, 0, -2.5);
        //point1 = new Vector3Dd(0, 0, 0.5);
    }

    public void createGUI()
    {
        JFrame mainWindowWidget;
        mainWindowWidget = new JFrame("VITRAL concept test - Cohen Sutherland 3D line clipping");

        cameraMode = PERSPECTIVEVIEW;

        canvas = new GLCanvas();

        canvas.addGLEventListener(this);
        canvas.addMouseListener(this);
        canvas.addMouseMotionListener(this);
        canvas.addKeyListener(this);

        controls = new ControlPanel(this);
        menubar = this.buildMenu();

        mainWindowWidget.setPreferredSize(new Dimension(800, 600));
        mainWindowWidget.add(canvas, BorderLayout.CENTER);
        mainWindowWidget.add(controls, BorderLayout.SOUTH);
        mainWindowWidget.setJMenuBar(menubar);
        mainWindowWidget.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);

        mainWindowWidget.pack();
        mainWindowWidget.setVisible(true);
    } 
    
    public void setPerspectiveView()
    {
        if ( cameraMode != PERSPECTIVEVIEW ) {
            camera1.setPosition(lastPerspectiveCamera.getPosition());
            camera1.setRotation(lastPerspectiveCamera.getRotation());
            camera1.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
            cameraMode = PERSPECTIVEVIEW;
        }
    }

    public void setTopView()
    {
        Matrix4x4d R = new Matrix4x4d();
        if ( cameraMode == PERSPECTIVEVIEW ) {
            lastPerspectiveCamera = new Camera(camera1);
        }
        cameraMode = TOPVIEW;
        camera1.setPosition(new Vector3Dd(0, 0, 5));
        R = R.eulerAnglesRotation(Math.toRadians(90), Math.toRadians(-90), 0);
        camera1.setRotation(R);
        camera1.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera1.setOrthogonalZoom(0.25);
    }

    public void setFrontView()
    {
        Matrix4x4d R = new Matrix4x4d();
        if ( cameraMode == PERSPECTIVEVIEW ) {
            lastPerspectiveCamera = new Camera(camera1);
        }
        cameraMode = TOPVIEW;
        camera1.setPosition(new Vector3Dd(0, -10, 0));
        R = R.eulerAnglesRotation(Math.toRadians(90), 0, 0);
        camera1.setRotation(R);
        camera1.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera1.setOrthogonalZoom(0.25);
    }

    public void setLeftView()
    {
        Matrix4x4d R = new Matrix4x4d();
        if ( cameraMode == PERSPECTIVEVIEW ) {
            lastPerspectiveCamera = new Camera(camera1);
        }
        cameraMode = TOPVIEW;
        camera1.setPosition(new Vector3Dd(-10, 0, 0));
        camera1.setRotation(R);
        camera1.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera1.setOrthogonalZoom(0.25);
    }
    
    public static void main (String[] args) {
        CohenSutherlandClipping3D instance = new CohenSutherlandClipping3D();
        instance.createGUI();
    }

    private void
    drawMark(GL2 gl, double delta)
    {
        gl.glBegin(GL2.GL_LINES);
            gl.glVertex3d(-delta/2, 0, 0);
            gl.glVertex3d(delta/2, 0, 0);
            gl.glVertex3d(0, -delta/2, 0);
            gl.glVertex3d(0, delta/2, 0);
            gl.glVertex3d(0, 0, -delta/2);
            gl.glVertex3d(0, 0, delta/2);
        gl.glEnd();
    }
    
    private void drawObjectsGL(GL2 gl)
    {
        gl.glEnable(GL2.GL_DEPTH_TEST);

        gl.glLoadIdentity();

        //-----------------------------------------------------------------
        gl.glLineWidth((float)2.0);
        gl.glBegin(GL2.GL_LINES);
        gl.glColor3d(1, 0, 0);
        gl.glVertex3d(0, 0, 0);
        gl.glVertex3d(1, 0, 0);

        gl.glColor3d(0, 1, 0);
        gl.glVertex3d(0, 0, 0);
        gl.glVertex3d(0, 1, 0);

        gl.glColor3d(0, 0, 1);
        gl.glVertex3d(0, 0, 0);
        gl.glVertex3d(0, 0, 1);
        gl.glEnd();

        Camera.ClippedLine3DResult clipped;

        camera2.updateVectors();

        // Note that clipLineCohenSutherlandPlanes gives the points in world
        // coordinates, without needing the NT matrix
        clipped = camera2.clipLineCohenSutherlandCanonicVolume(point0, point1);

        Matrix4x4d NT = camera2.getNormalizingTransformation().inverse();

        Vector3Dd clippedPoint0 = NT.multiply(clipped.clipped0());
        Vector3Dd clippedPoint1 = NT.multiply(clipped.clipped1());

        //-----------------------------------------------------------------
        double delta = 0.1;

        gl.glLoadIdentity();
        gl.glTranslated(point0.x(), point0.y(), point0.z());
        gl.glLineWidth((float)1.0);
        gl.glColor3d(1, 1, 1);
        drawMark(gl, delta);

        gl.glLoadIdentity();
        gl.glTranslated(point1.x(), point1.y(), point1.z());
        gl.glLineWidth((float)1.0);
        gl.glColor3d(1, 1, 0);
        drawMark(gl, delta);

        //-----------------------------------------------------------------
        gl.glLoadIdentity();
        gl.glLineWidth((float)1.0);
        gl.glColor3d(1, 0, 1);
        gl.glBegin(GL2.GL_LINES);
            gl.glVertex3d(point0.x(), point0.y(), point0.z());
            gl.glVertex3d(point1.x(), point1.y(), point1.z());
        gl.glEnd();
        if ( clipped.accepted() ) {
            gl.glLineWidth((float)5.0);
            gl.glBegin(GL2.GL_LINES);
                gl.glVertex3d(clippedPoint0.x(), clippedPoint0.y(),
                    clippedPoint0.z());
                gl.glVertex3d(clippedPoint1.x(), clippedPoint1.y(),
                    clippedPoint1.z());
            gl.glEnd();
        }
        //-----------------------------------------------------------------
    }

    /** Called by drawable to initiate drawing */
    @Override
    public void display(GLAutoDrawable drawable) {
        GL2 gl = drawable.getGL().getGL2();

        gl.glClearColor(0, 0, 0, 1);
        gl.glClear(GL2.GL_COLOR_BUFFER_BIT | GL2.GL_DEPTH_BUFFER_BIT);
        gl.glColor3d(1, 1, 1);

        Jogl2CameraRenderer.activate(gl, camera1);

        drawObjectsGL(gl);

        gl.glLoadIdentity();
        Jogl2CameraRenderer.draw(gl, camera2);
    }
   
    /** Not used method, but needed to instanciate GLEventListener */
    @Override
    public void init(GLAutoDrawable drawable) {
        ;
    }

    /** Not used method, but needed to instanciate GLEventListener */
    @Override
    public void dispose(GLAutoDrawable drawable) {
        ;
    }

    /** Not used method, but needed to instanciate GLEventListener */
    public void displayChanged(GLAutoDrawable drawable, boolean a, boolean b) {
        ;
    }
    
    /** Called to indicate the drawing surface has been moved and/or resized */
    @Override
    public void reshape (GLAutoDrawable drawable,
                         int x,
                         int y,
                         int width,
                         int height) {
        GL2 gl = drawable.getGL().getGL2();
        gl.glViewport(0, 0, width, height); 

        camera1.updateViewportResize(width, height);
    }   

    @Override
    public void mouseEntered(MouseEvent e) {
        canvas.requestFocusInWindow();
    }

    @Override
    public void mouseExited(MouseEvent e) {
        //System.out.println("Mouse exited");
    }

    @Override
    public void mousePressed(MouseEvent e) {
        if ( cameraController.processMousePressedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseReleased(MouseEvent e) {
        if ( cameraController.processMouseReleasedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseClicked(MouseEvent e) {
        if ( cameraController.processMouseClickedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseMoved(MouseEvent e) {
        if ( cameraController.processMouseMovedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseDragged(MouseEvent e) {
        if ( cameraController.processMouseDraggedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    /**
       WARNING: It is not working... check pending
    */
    @Override
    public void mouseWheelMoved(MouseWheelEvent e) {
        System.out.println(".");
        if ( cameraController.processMouseWheelEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    @Override
    public void keyPressed(KeyEvent e) {
        if ( e.getKeyCode() == KeyEvent.VK_ESCAPE ) {
            System.exit(0);
        }

        if ( cameraController.processKeyPressedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    @Override
    public void keyReleased(KeyEvent e) {
        if ( cameraController.processKeyReleasedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    /**
       Do NOT call your controller from the `keyTyped` method, or the controller
       will be invoked twice for each key. Call it only from the `keyPressed` and
       `keyReleased` method
    */
    @Override
    public void keyTyped(KeyEvent e) {
        ;
    }

    public JMenuBar buildMenu()
    {
        //------------------------------------------------------------
        JMenuBar newMenubar;
        JMenu popup;
        JMenuItem option;

        newMenubar = new JMenuBar();

        //------------------------------------------------------------
        popup = new JMenu("File");
        newMenubar.add(popup);
        option = popup.add(new JMenuItem("Exit"));
        option.addActionListener(new ActionListener() {
            @Override
                public void actionPerformed(ActionEvent e) {
                    System.exit(0);
                }});
        popup.getPopupMenu().setLightWeightPopupEnabled(false);

        //------------------------------------------------------------
        popup = new JMenu("Help");
        newMenubar.add(popup);
        option = popup.add(new JMenuItem("About"));
        MyActionListener mostrador_ayuda = new MyActionListener(newMenubar);
        option.addActionListener(mostrador_ayuda);
        popup.getPopupMenu().setLightWeightPopupEnabled(false);

        //------------------------------------------------------------

        return newMenubar;
    }

    public Camera getCamera1() {
        return camera1;
    }

    public Camera getCamera2() {
        return camera2;
    }

    public Camera getLastPerspectiveCamera() {
        return lastPerspectiveCamera;
    }

    public Vector3Dd getPoint0() {
        return point0;
    }

    public void setPoint0(Vector3Dd value) {
        point0 = value;
    }

    public Vector3Dd getPoint1() {
        return point1;
    }

    public void setPoint1(Vector3Dd value) {
        point1 = value;
    }

    public Vector3Dd getTestVector() {
        return testVector;
    }

    public CameraController getCameraController() {
        return cameraController;
    }

    public void setCameraController(CameraController value) {
        cameraController = value;
    }

    public GLCanvas getCanvas() {
        return canvas;
    }
}
