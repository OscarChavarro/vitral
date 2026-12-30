package vsdk.toolkit.gui.viewport;

import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.gui.camera.CameraController;
import vsdk.toolkit.gui.camera.CameraControllerAquynza;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.gui.RendererConfigurationController;
import vsdk.toolkit.gui.gizmo.InputGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmoInteractionTechnique;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;
import vsdk.toolkit.gui.gizmo.ScaleGizmoInteractionTechnique;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmoInteractionTechnique;

public class ViewportInteractionTechniques
{
    /// OWN: part of this object; released with it.
    private final CameraController cameraController;
    /// OWN: part of this object; released with it.
    private final RendererConfigurationController qualityController;
    /// OWN: part of this object; released with it.
    private final TranslateGizmo translationGizmo;
    /// OWN: part of this object; released with it.
    private final TranslateGizmoInteractionTechnique translationTechnique;
    /// OWN: part of this object; released with it.
    private final RotateGizmo rotateGizmo;
    /// OWN: part of this object; released with it.
    private final RotateGizmoInteractionTechnique rotationTechnique;
    /// OWN: part of this object; released with it.
    private final ScaleGizmo scaleGizmo;
    /// OWN: part of this object; released with it.
    private final ScaleGizmoInteractionTechnique scaleTechnique;

    /// BORROW: `cameraRef`: camera of the caller, kept by the camera controller and the gizmos;
    /// must outlive them or be replaced before.
    /// BORROW: `rendererConfigurationRef`: kept in attribute `qualitySelectionRef` (see its owner).
    public ViewportInteractionTechniques(Camera cameraRef,
                                         RendererConfiguration rendererConfigurationRef)
    {
        cameraController = new CameraControllerAquynza(cameraRef);
        qualityController = new RendererConfigurationController(rendererConfigurationRef);
        translationGizmo = new TranslateGizmo(cameraRef);
        translationTechnique = new TranslateGizmoInteractionTechnique(translationGizmo);
        rotateGizmo = new RotateGizmo(cameraRef);
        rotationTechnique = new RotateGizmoInteractionTechnique(rotateGizmo);
        scaleGizmo = new ScaleGizmo(cameraRef);
        scaleTechnique = new ScaleGizmoInteractionTechnique(scaleGizmo);
    }

    /// BORROW (return): attribute `cameraController`.
    public CameraController getCameraController()
    {
        return cameraController;
    }

    /// BORROW (return): attribute `qualityController`.
    public RendererConfigurationController getQualityController()
    {
        return qualityController;
    }

    /// BORROW (return): attribute `translationGizmo`.
    public TranslateGizmo getTranslationGizmo()
    {
        return translationGizmo;
    }

    /// BORROW (return): attribute `translationTechnique`.
    public TranslateGizmoInteractionTechnique getTranslationTechnique()
    {
        return translationTechnique;
    }

    /// BORROW (return): attribute `rotateGizmo`.
    public RotateGizmo getRotateGizmo()
    {
        return rotateGizmo;
    }

    /// BORROW (return): attribute `rotationTechnique`.
    public RotateGizmoInteractionTechnique getRotationTechnique()
    {
        return rotationTechnique;
    }

    /// BORROW (return): attribute `scaleGizmo`.
    public ScaleGizmo getScaleGizmo()
    {
        return scaleGizmo;
    }

    /// BORROW: `cameraRef`: camera of the caller, kept only by the camera controller; must outlive
    /// it or be replaced before.
    public void setCamera(Camera cameraRef)
    {
        cameraController.setCamera(cameraRef);
    }

    /// BORROW: `rendererConfigurationRef`: kept in attribute `qualitySelectionRef` (see its owner).
    public void setRendererConfiguration(RendererConfiguration rendererConfigurationRef)
    {
        qualityController.setRendererConfiguration(rendererConfigurationRef);
    }

    public boolean processCameraKeyPressedEvent(KeyEvent event)
    {
        return cameraController.processKeyPressedEvent(event);
    }

    public boolean processCameraKeyReleasedEvent(KeyEvent event)
    {
        return cameraController.processKeyReleasedEvent(event);
    }

    public boolean processCameraMousePressedEvent(MouseEvent event)
    {
        return cameraController.processMousePressedEvent(event);
    }

    public boolean processCameraMouseReleasedEvent(MouseEvent event)
    {
        return cameraController.processMouseReleasedEvent(event);
    }

    public boolean processCameraMouseClickedEvent(MouseEvent event)
    {
        return cameraController.processMouseClickedEvent(event);
    }

    public boolean processCameraMouseMovedEvent(MouseEvent event)
    {
        return cameraController.processMouseMovedEvent(event);
    }

    public boolean processCameraMouseDraggedEvent(MouseEvent event)
    {
        return cameraController.processMouseDraggedEvent(event);
    }

    public boolean processCameraMouseWheelEvent(MouseEvent event)
    {
        return cameraController.processMouseWheelEvent(event);
    }

    public boolean processQualityKeyPressedEvent(KeyEvent event)
    {
        return qualityController.processKeyPressedEvent(event);
    }

    /**
    @return the input gizmo that shows and edits the coordinates of the
    translation gizmo
    */
    /// BORROW (return): result of `TranslateGizmo.getInputGizmo`.
    public InputGizmo getTranslationInputGizmo()
    {
        return translationGizmo.getInputGizmo();
    }

    /**
    @param event key press
    @return true if the input gizmo of the translation gizmo uses the key
    */
    public boolean isTranslationInputGizmoKey(KeyEvent event)
    {
        return translationTechnique.isInputGizmoKey(event);
    }

    public boolean processTranslationKeyPressedEvent(KeyEvent event)
    {
        return translationTechnique.processKeyPressedEvent(event);
    }

    public boolean processTranslationMousePressedEvent(MouseEvent event)
    {
        return translationTechnique.processMousePressedEvent(event);
    }

    /**
    Processes the press of a mouse button over a viewport, starting a
    translation gesture confined to it (see `getTranslationDragViewport`).
    @param event event with coordinates relative to the viewport
    @param viewportRef viewport where the button was pressed
    @return false (a press never changes the gizmo)
    */
    /// BORROW: `viewportRef`: kept in attribute `dragViewportRef` (see its owner).
    public boolean processTranslationMousePressedEvent(MouseEvent event, Viewport viewportRef)
    {
        return translationTechnique.processMousePressedEvent(event, viewportRef);
    }

    /**
    @return the viewport where the translation gesture in course started, or
    null if there is none
    */
    /// BORROW (return): result of `TranslateGizmoInteractionTechnique.getDragViewport`.
    public Viewport getTranslationDragViewport()
    {
        return translationTechnique.getDragViewport();
    }

    /**
    @param enabled true if the caller is able to place the cursor when the
    translation technique requests it
    */
    public void setTranslationCursorWrapEnabled(boolean enabled)
    {
        translationTechnique.setCursorWrapEnabled(enabled);
    }

    /**
    @return the pending request to place the cursor while dragging, or null
    */
    public TranslateGizmoInteractionTechnique.CursorWarp consumeTranslationCursorWarp()
    {
        return translationTechnique.consumeCursorWarp();
    }

    public boolean processTranslationMouseReleasedEvent(MouseEvent event)
    {
        return translationTechnique.processMouseReleasedEvent(event);
    }

    public boolean processTranslationMouseClickedEvent(MouseEvent event)
    {
        return translationTechnique.processMouseClickedEvent(event);
    }

    public boolean processTranslationMouseMovedEvent(MouseEvent event)
    {
        return translationTechnique.processMouseMovedEvent(event);
    }

    public boolean processTranslationMouseDraggedEvent(MouseEvent event)
    {
        return translationTechnique.processMouseDraggedEvent(event);
    }

    /**
    @return the input gizmo that shows and edits the angles of the rotation
    gizmo
    */
    /// BORROW (return): result of `RotateGizmo.getInputGizmo`.
    public InputGizmo getRotationInputGizmo()
    {
        return rotateGizmo.getInputGizmo();
    }

    /**
    @param event key press
    @return true if the input gizmo of the rotation gizmo uses the key
    */
    public boolean isRotationInputGizmoKey(KeyEvent event)
    {
        return rotationTechnique.isInputGizmoKey(event);
    }

    public boolean processRotateKeyPressedEvent(KeyEvent event)
    {
        return rotationTechnique.processKeyPressedEvent(event);
    }

    public boolean processRotationMousePressedEvent(MouseEvent event)
    {
        return rotationTechnique.processMousePressedEvent(event);
    }

    /**
    Processes the press of a mouse button over a viewport, starting a rotation
    gesture confined to it if the pointer is over a ring (see
    `getRotationDragViewport`).
    @param event event with coordinates relative to the viewport
    @param viewportRef viewport where the button was pressed
    @return false (a press never changes the gizmo)
    */
    /// BORROW: `viewportRef`: kept in attribute `dragViewportRef` (see its owner).
    public boolean processRotationMousePressedEvent(MouseEvent event, Viewport viewportRef)
    {
        return rotationTechnique.processMousePressedEvent(event, viewportRef);
    }

    /**
    @return the viewport where the rotation gesture in course started, or null
    if there is none
    */
    /// BORROW (return): result of `RotateGizmoInteractionTechnique.getDragViewport`.
    public Viewport getRotationDragViewport()
    {
        return rotationTechnique.getDragViewport();
    }

    public boolean processRotationMouseReleasedEvent(MouseEvent event)
    {
        return rotationTechnique.processMouseReleasedEvent(event);
    }

    public boolean processRotationMouseDraggedEvent(MouseEvent event)
    {
        return rotationTechnique.processMouseDraggedEvent(event);
    }

    public boolean processRotationMouseClickedEvent(MouseEvent event)
    {
        return rotationTechnique.processMouseClickedEvent(event);
    }

    public boolean processRotationMouseMovedEvent(MouseEvent event)
    {
        return rotationTechnique.processMouseMovedEvent(event);
    }

    public boolean processScaleKeyPressedEvent(KeyEvent event)
    {
        return scaleTechnique.processKeyPressedEvent(event);
    }

    /**
    @return the input gizmo that shows and edits the scale factors of the
    scale gizmo
    */
    /// BORROW (return): result of `ScaleGizmo.getInputGizmo`.
    public InputGizmo getScaleInputGizmo()
    {
        return scaleGizmo.getInputGizmo();
    }

    /**
    @param event key press
    @return true if the input gizmo of the scale gizmo uses the key
    */
    public boolean isScaleInputGizmoKey(KeyEvent event)
    {
        return scaleTechnique.isInputGizmoKey(event);
    }

    /**
    @return the interaction technique that hovers, selects and drags the
    handles of the scale gizmo
    */
    /// BORROW (return): attribute `scaleTechnique`.
    public ScaleGizmoInteractionTechnique getScaleTechnique()
    {
        return scaleTechnique;
    }

    public boolean processScaleMousePressedEvent(MouseEvent event)
    {
        return scaleTechnique.processMousePressedEvent(event);
    }

    /**
    Processes the press of a mouse button over a viewport, starting a scale
    gesture confined to it if the pointer is over a handle (see
    `getScaleDragViewport`).
    @param event event with coordinates relative to the viewport
    @param viewportRef viewport where the button was pressed
    @return false (a press never changes the gizmo)
    */
    /// BORROW: `viewportRef`: kept in attribute `dragViewportRef` (see its owner).
    public boolean processScaleMousePressedEvent(MouseEvent event, Viewport viewportRef)
    {
        return scaleTechnique.processMousePressedEvent(event, viewportRef);
    }

    /**
    @return the viewport where the scale gesture in course started, or null
    if there is none
    */
    /// BORROW (return): result of `ScaleGizmoInteractionTechnique.getDragViewport`.
    public Viewport getScaleDragViewport()
    {
        return scaleTechnique.getDragViewport();
    }

    public boolean processScaleMouseReleasedEvent(MouseEvent event)
    {
        return scaleTechnique.processMouseReleasedEvent(event);
    }

    public boolean processScaleMouseDraggedEvent(MouseEvent event)
    {
        return scaleTechnique.processMouseDraggedEvent(event);
    }

    public boolean processScaleMouseClickedEvent(MouseEvent event)
    {
        return scaleTechnique.processMouseClickedEvent(event);
    }

    public boolean processScaleMouseMovedEvent(MouseEvent event)
    {
        return scaleTechnique.processMouseMovedEvent(event);
    }
}
