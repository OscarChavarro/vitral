//import java.awt.event.KeyEvent;

import java.awt.event.KeyListener;
import java.awt.event.MouseEvent;
import java.awt.event.MouseWheelEvent;
import java.awt.event.MouseListener;
import java.awt.event.MouseWheelListener;
import java.awt.event.MouseMotionListener;
import com.jogamp.opengl.awt.GLJPanel;
import com.jogamp.opengl.util.Animator;

import vsdk.toolkit.gui.AwtSystem; // Controller elements
import vsdk.toolkit.gui.camera.CameraController;
import vsdk.toolkit.gui.camera.CameraControllerAquynza;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.AwtSystem;

public class EventDispatcher implements 
    KeyListener, MouseListener, MouseMotionListener, MouseWheelListener
{
    private JoglDrawingArea drawingArea;
    private GLJPanel canvas;
    private StereoSceneExample parent;
    private CameraController cameraController;

    public EventDispatcher(StereoSceneExample parent)
    {
        this.drawingArea = null;
        this.canvas = null;
        this.parent = parent;
        cameraController = new CameraControllerAquynza(parent.getScene().getCamera());
    }

    public void setDrawingArea(JoglDrawingArea drawingArea)
    {
        this.drawingArea = drawingArea;
    }

    public void setCanvas(GLJPanel canvas)
    {
        this.canvas = canvas;
    }

    public void keyPressed(java.awt.event.KeyEvent e)
    {
        KeyEvent vsdke;
        vsdke = AwtSystem.awt2vsdkEvent(e);

        switch ( vsdke.getKeycode() ) {
          case KeyEvent.KEY_0:
            if ( parent.getAnimator() == null ) {
                parent.setAnimator(new Animator(parent.getCanvas()));
                parent.getAnimator().start();
                parent.setRotating(true);
            }
            else if ( !parent.getAnimator().isStarted() ) {
                parent.getAnimator().start();
                parent.setRotating(true);
            }
            else if ( parent.getAnimator().isAnimating() ) {
                parent.getAnimator().pause();
                parent.setRotating(false);
            }
            else {
                parent.getAnimator().resume();
                parent.setRotating(true);
            }
            break;
          case KeyEvent.KEY_ESC:
            System.exit(0);
            break;
          case KeyEvent.KEY_1:
            parent.setStereoStrategyId(1);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_2:
            parent.setStereoStrategyId(2);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_3:
            parent.setStereoStrategyId(3);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_4:
            parent.setStereoStrategyId(4);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_5:
            parent.setStereoStrategyId(5);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_6:
            parent.setStereoStrategyId(6);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_7:
            parent.setStereoStrategyId(7);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_8:
            parent.setStereoStrategyId(8);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_9:
            parent.setStereoStrategyId(9);
            parent.destroyGUI();
            parent.createGUI();
            break;
          case KeyEvent.KEY_f:
            parent.destroyGUI();
            parent.swithFullScreenMode();
            parent.createGUI();
            break;
          case KeyEvent.KEY_d:
            parent.getScene().setEyeDistance(parent.getScene().getEyeDistance() - 0.01);
            if ( parent.getScene().getEyeDistance() < 0.0 ) {
                parent.getScene().setEyeDistance(0.0);
            }
            System.out.printf("Eye distance: %.3f\n", parent.getScene().getEyeDistance());
            break;
          case KeyEvent.KEY_D:
            parent.getScene().setEyeDistance(parent.getScene().getEyeDistance() + 0.01);
            System.out.printf("Eye distance: %.3f\n", parent.getScene().getEyeDistance());
            break;

          case KeyEvent.KEY_t:
            parent.getScene().setEyeTorsionAngle(parent.getScene().getEyeTorsionAngle() - 0.1);
            if ( parent.getScene().getEyeTorsionAngle() < 0.0 ) {
                parent.getScene().setEyeTorsionAngle(0.0);
            }
            System.out.printf("Eye angle: %.2f\n", parent.getScene().getEyeTorsionAngle());
            break;
          case KeyEvent.KEY_T:
            parent.getScene().setEyeTorsionAngle(parent.getScene().getEyeTorsionAngle() + 0.1);
            System.out.printf("Eye angle: %.2f\n", parent.getScene().getEyeTorsionAngle());
            break;

          case KeyEvent.KEY_c:
            if ( parent.getStereoStrategy() != null ) {
                if ( parent.getStereoStrategy().getSwapChannels() ) {
                    parent.getStereoStrategy().setSwapChannels(false);
                }
                else {
                    parent.getStereoStrategy().setSwapChannels(true);
                }
            }
            break;
        }

        if ( cameraController.processKeyPressedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            ;
        }

        canvas.repaint();
    }

    public void keyReleased(java.awt.event.KeyEvent e) 
    {
        if ( cameraController.processKeyReleasedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    /**
    Do NOT call your controller from the `keyTyped` method, or the controller
    will be invoked twice for each key. Call it only from the `keyPressed` and
    `keyReleased` method
    */
    public void keyTyped(java.awt.event.KeyEvent e)
    {
        ;
    }

    public void mouseEntered(MouseEvent e)
    {
        canvas.requestFocusInWindow();
    }

    public void mouseExited(MouseEvent e) 
    {
        ;
    }

    public void mousePressed(MouseEvent e)
    {
        if ( cameraController.processMousePressedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    public void mouseReleased(MouseEvent e)
    {
        if ( cameraController.processMouseReleasedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    public void mouseClicked(MouseEvent e)
    {
        if ( cameraController.processMouseClickedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    public void mouseMoved(MouseEvent e)
    {
        if ( cameraController.processMouseMovedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    public void mouseDragged(MouseEvent e)
    {
        if ( cameraController.processMouseDraggedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    public void mouseWheelMoved(MouseWheelEvent e)
    {
        if ( cameraController.processMouseWheelEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

}
