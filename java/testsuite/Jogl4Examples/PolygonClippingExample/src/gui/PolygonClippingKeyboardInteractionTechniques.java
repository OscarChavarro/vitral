package gui;

import model.PolygonClippingDebuggerModel;
import vsdk.toolkit.gui.KeyEvent;

public class PolygonClippingKeyboardInteractionTechniques
{
    public interface Actions
    {
        void requestExit();
        void rebuildScene();
        void toggleFullscreen();
        void requestSnapshot();
    }

    public boolean processPressed(PolygonClippingDebuggerModel model,
        KeyEvent event, Actions actions)
    {
        boolean repaint = false;
        boolean handled = false;
        boolean handledLetterShortcut = false;

        if ( event.getKeycode() == KeyEvent.KEY_ESC ) {
            actions.requestExit();
            return false;
        }

        switch ( event.getKeycode() ) {
          case KeyEvent.KEY_1:
            model.stepTest(-1);
            actions.rebuildScene();
            handled = true;
            break;
          case KeyEvent.KEY_2:
            model.stepTest(1);
            actions.rebuildScene();
            handled = true;
            break;
          case KeyEvent.KEY_3:
            model.cycleOperation();
            actions.rebuildScene();
            handled = true;
            break;
          case KeyEvent.KEY_SPACE:
            model.setShowReferenceFrame(!model.isShowReferenceFrame());
            handled = true;
            break;
          case KeyEvent.KEY_c, KeyEvent.KEY_C:
            model.setShowClipPolygon(!model.isShowClipPolygon());
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_s, KeyEvent.KEY_S:
            model.setShowSubjectPolygon(!model.isShowSubjectPolygon());
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_i, KeyEvent.KEY_I:
            model.setShowInnerPolygon(!model.isShowInnerPolygon());
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_o, KeyEvent.KEY_O:
            model.setShowOuterPolygon(!model.isShowOuterPolygon());
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_p, KeyEvent.KEY_P:
            model.setShowIntersections(!model.isShowIntersections());
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_t:
            // Lowercase 't' keeps its original behaviour from prior commits:
            // toggling whether polygon surfaces are filled.
            model.setShowFilledPolygons(!model.isShowFilledPolygons());
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_T:
            // Uppercase 'T' cycles the surface tessellation mode
            // (GLU vs monotone-decomposition triangulation).
            model.cyclePolygonSurfaceTessellationMode();
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_g, KeyEvent.KEY_G:
            model.setShowFilledPolygons(!model.isShowFilledPolygons());
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_h, KeyEvent.KEY_H:
            actions.requestSnapshot();
            handled = true;
            handledLetterShortcut = true;
            break;
          case KeyEvent.KEY_f, KeyEvent.KEY_F:
            actions.toggleFullscreen();
            handled = true;
            handledLetterShortcut = true;
            break;
          default:
            break;
        }

        if ( !handledLetterShortcut
             && model.getCameraController().processKeyPressedEvent(event) ) {
            repaint = true;
        }
        if ( model.getQualityController().processKeyPressedEvent(event) ) {
            repaint = true;
        }

        return repaint || handled;
    }
}
