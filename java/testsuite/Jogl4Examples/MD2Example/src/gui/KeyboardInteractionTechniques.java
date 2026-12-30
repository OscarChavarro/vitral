package gui;

import model.DebuggerModel;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.light.Light;

public class KeyboardInteractionTechniques {
    public static final double DELTA_MOVEMENT = 10.0;

    private final DebuggerModel model;

    public KeyboardInteractionTechniques(DebuggerModel model)
    {
        this.model = model;
    }

    public boolean processKeyPressedEvent(vsdk.toolkit.gui.KeyEvent keyEvent)
    {
        if ( keyEvent == null || model == null || model.getMd2Mesh() == null ) {
            return false;
        }

        short[] animStartEnd = new short[2];
        if ( keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_1 ) {
            model.getMd2Mesh().returnStartEndAnim(model.getMd2Mesh().getCurrentAnimationInd(), animStartEnd);
            if ( model.getMd2Mesh().getCurrentAnimationInd() == animStartEnd[0] ) {
                model.getMd2Mesh().setCurrentAnimationInd(model.getMd2Mesh().getMaxAnimationInd());
            }
            else {
                model.getMd2Mesh().setCurrentAnimationInd((short)(model.getMd2Mesh().getCurrentAnimationInd() - 1));
            }
            return true;
        }
        if ( keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_2 ) {
            model.getMd2Mesh().setCurrentAnimationInd((short)(model.getMd2Mesh().getCurrentAnimationInd() + 1));
            return true;
        }
        if ( keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_3 ) {
            cycleSelectedObject(-1);
            return true;
        }
        if ( keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_4 ) {
            cycleSelectedObject(1);
            return true;
        }
        if ( keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_I ) {
            System.out.println(model.getQualitySelection());
            return true;
        }
        if ( isMovementKey(keyEvent) && model.getSelectedObject() >= 0 ) {
            moveSelectedLight(keyEvent);
            return true;
        }

        return false;
    }

    public boolean processKeyReleasedEvent(vsdk.toolkit.gui.KeyEvent keyEvent)
    {
        return false;
    }

    public static boolean isMovementKey(vsdk.toolkit.gui.KeyEvent keyEvent)
    {
        if ( keyEvent == null ) {
            return false;
        }
        return keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_x ||
               keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_X ||
               keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_y ||
               keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_Y ||
               keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_z ||
               keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_Z;
    }

    private void cycleSelectedObject(int direction)
    {
        int lightCount = model.getLights() != null ? model.getLights().size() : 0;
        int totalObjects = lightCount + 1; // camera + lights
        if ( totalObjects <= 0 ) {
            model.setSelectedObject(-1);
            return;
        }

        int currentIndex = model.getSelectedObject() + 1;
        int next = (currentIndex + direction) % totalObjects;
        if ( next < 0 ) {
            next += totalObjects;
        }
        model.setSelectedObject(next - 1);
    }

    private void moveSelectedLight(vsdk.toolkit.gui.KeyEvent keyEvent)
    {
        if ( model.getLights() == null || model.getSelectedObject() < 0 ||
             model.getSelectedObject() >= model.getLights().size() ) {
            return;
        }
        Light selectedLight = model.getLights().get(model.getSelectedObject());
        if ( selectedLight == null ) {
            return;
        }

        Vector3Dd p = selectedLight.getPosition();
        switch ( keyEvent.getKeycode() ) {
          case vsdk.toolkit.gui.KeyEvent.KEY_x:
            p = p.withX(p.x() - DELTA_MOVEMENT);
            break;
          case vsdk.toolkit.gui.KeyEvent.KEY_X:
            p = p.withX(p.x() + DELTA_MOVEMENT);
            break;
          case vsdk.toolkit.gui.KeyEvent.KEY_y:
            p = p.withY(p.y() - DELTA_MOVEMENT);
            break;
          case vsdk.toolkit.gui.KeyEvent.KEY_Y:
            p = p.withY(p.y() + DELTA_MOVEMENT);
            break;
          case vsdk.toolkit.gui.KeyEvent.KEY_z:
            p = p.withZ(p.z() - DELTA_MOVEMENT);
            break;
          case vsdk.toolkit.gui.KeyEvent.KEY_Z:
            p = p.withZ(p.z() + DELTA_MOVEMENT);
            break;
          default:
            return;
        }
        selectedLight.setPosition(p);
    }
}
