#ifndef __VWPRT_INTRCTN_TCHNQS__
#define __VWPRT_INTRCTN_TCHNQS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmoInteractionTechnique.h"

class Camera;
class CameraController;
class InputGizmo;
class RendererConfiguration;
class RendererConfigurationController;
class RotateGizmo;
class RotateGizmoInteractionTechnique;
class ScaleGizmo;
class ScaleGizmoInteractionTechnique;
class TranslateGizmo;
class Viewport;

/**
Set of interaction techniques (camera controller, renderer configuration
controller and transformation gizmos with their techniques) used over the
viewports of a `ViewportSet`. It owns all of them; the camera and the
renderer configuration are referenced, not owned.
*/
class ViewportInteractionTechniques {
private:
    /// OWN: deleted in `ViewportInteractionTechniques::~ViewportInteractionTechniques`.
    CameraController* cameraController;
    /// OWN: deleted in `ViewportInteractionTechniques::~ViewportInteractionTechniques`.
    RendererConfigurationController* qualityController;
    /// OWN: deleted in `ViewportInteractionTechniques::~ViewportInteractionTechniques`.
    TranslateGizmo* translationGizmo;
    /// OWN: deleted in `ViewportInteractionTechniques::~ViewportInteractionTechniques`.
    TranslateGizmoInteractionTechnique* translationTechnique;
    /// OWN: deleted in `ViewportInteractionTechniques::~ViewportInteractionTechniques`.
    RotateGizmo* rotateGizmo;
    /// OWN: deleted in `ViewportInteractionTechniques::~ViewportInteractionTechniques`.
    RotateGizmoInteractionTechnique* rotationTechnique;
    /// OWN: deleted in `ViewportInteractionTechniques::~ViewportInteractionTechniques`.
    ScaleGizmo* scaleGizmo;
    /// OWN: deleted in `ViewportInteractionTechniques::~ViewportInteractionTechniques`.
    ScaleGizmoInteractionTechnique* scaleTechnique;

    ViewportInteractionTechniques(const ViewportInteractionTechniques& other);
    ViewportInteractionTechniques& operator=(
        const ViewportInteractionTechniques& other);

public:
    /// BORROW: `cameraRef`: camera of the caller, kept by the camera controller and the gizmos;
    /// must outlive them or be replaced before.
    /// BORROW: `rendererConfigurationRef`: kept in attribute `qualitySelectionRef` (see its owner);
    /// never deleted here.
    ViewportInteractionTechniques(Camera* cameraRef,
                                  RendererConfiguration* rendererConfigurationRef);
    virtual ~ViewportInteractionTechniques();

    /// BORROW (return): attribute `cameraController`; never deleted by the caller.
    CameraController* getCameraController() const;
    /// BORROW (return): attribute `qualityController`; never deleted by the caller.
    RendererConfigurationController* getQualityController() const;
    /// BORROW (return): attribute `translationGizmo`; never deleted by the caller.
    TranslateGizmo* getTranslationGizmo() const;
    /// BORROW (return): attribute `translationTechnique`; never deleted by the caller.
    TranslateGizmoInteractionTechnique* getTranslationTechnique() const;
    /// BORROW (return): attribute `rotateGizmo`; never deleted by the caller.
    RotateGizmo* getRotateGizmo() const;
    /// BORROW (return): attribute `rotationTechnique`; never deleted by the caller.
    RotateGizmoInteractionTechnique* getRotationTechnique() const;
    /// BORROW (return): attribute `scaleGizmo`; never deleted by the caller.
    ScaleGizmo* getScaleGizmo() const;
    /// BORROW: `cameraRef`: camera of the caller, kept only by the camera controller; must outlive
    /// it or be replaced before.
    void setCamera(Camera* cameraRef);
    /// BORROW: `rendererConfigurationRef`: kept in attribute `qualitySelectionRef` (see its owner);
    /// never deleted here.
    void setRendererConfiguration(RendererConfiguration* rendererConfigurationRef);

    BOOLEAN processCameraKeyPressedEvent(const KeyEvent& event);
    BOOLEAN processCameraKeyReleasedEvent(const KeyEvent& event);
    BOOLEAN processCameraMousePressedEvent(const MouseEvent& event);
    BOOLEAN processCameraMouseReleasedEvent(const MouseEvent& event);
    BOOLEAN processCameraMouseClickedEvent(const MouseEvent& event);
    BOOLEAN processCameraMouseMovedEvent(const MouseEvent& event);
    BOOLEAN processCameraMouseDraggedEvent(const MouseEvent& event);
    BOOLEAN processCameraMouseWheelEvent(const MouseEvent& event);
    BOOLEAN processQualityKeyPressedEvent(const KeyEvent& event);

    /**
    @return the input gizmo that shows and edits the coordinates of the
    translation gizmo
    */
    /// BORROW (return): result of `TranslateGizmo::getInputGizmo`; never deleted by the caller.
    InputGizmo* getTranslationInputGizmo();

    /**
    @return true if the input gizmo of the translation gizmo uses the key
    */
    BOOLEAN isTranslationInputGizmoKey(const KeyEvent& event);
    BOOLEAN processTranslationKeyPressedEvent(const KeyEvent& event);
    BOOLEAN processTranslationMousePressedEvent(const MouseEvent& event);

    /**
    Processes the press of a mouse button over a viewport, starting a
    translation gesture confined to it (see `getTranslationDragViewport`).
    @return false (a press never changes the gizmo)
    */
    /// BORROW: `viewportRef`: kept in attribute `dragViewportRef` (see its owner); never deleted
    /// here.
    BOOLEAN processTranslationMousePressedEvent(const MouseEvent& event,
                                             Viewport* viewportRef);

    /**
    @return the viewport where the translation gesture in course started, or
    null if there is none
    */
    /// BORROW (return): result of `TranslateGizmoInteractionTechnique::getDragViewport`; never
    /// deleted by the caller.
    Viewport* getTranslationDragViewport() const;

    /**
    @param enabled true if the caller is able to place the cursor when the
    translation technique requests it
    */
    void setTranslationCursorWrapEnabled(BOOLEAN enabled);

    /**
    @param outWarpRef the pending request to place the cursor while dragging
    @return true if there was a pending request (the Java version returns
    null when there is none)
    */
    /// BORROW: `outWarpRef`: valid during the call; never deleted here.
    BOOLEAN consumeTranslationCursorWarp(
        TranslateGizmoInteractionTechnique::CursorWarp* outWarpRef);
    BOOLEAN processTranslationMouseReleasedEvent(const MouseEvent& event);
    BOOLEAN processTranslationMouseClickedEvent(const MouseEvent& event);
    BOOLEAN processTranslationMouseMovedEvent(const MouseEvent& event);
    BOOLEAN processTranslationMouseDraggedEvent(const MouseEvent& event);

    /**
    @return the input gizmo that shows and edits the angles of the rotation
    gizmo
    */
    /// BORROW (return): result of `RotateGizmo::getInputGizmo`; never deleted by the caller.
    InputGizmo* getRotationInputGizmo();
    BOOLEAN isRotationInputGizmoKey(const KeyEvent& event);
    BOOLEAN processRotateKeyPressedEvent(const KeyEvent& event);
    BOOLEAN processRotationMousePressedEvent(const MouseEvent& event);

    /**
    Processes the press of a mouse button over a viewport, starting a
    rotation gesture confined to it if the pointer is over a ring.
    @return false (a press never changes the gizmo)
    */
    /// BORROW: `viewportRef`: kept in attribute `dragViewportRef` (see its owner); never deleted
    /// here.
    BOOLEAN processRotationMousePressedEvent(const MouseEvent& event,
                                          Viewport* viewportRef);
    /// BORROW (return): result of `RotateGizmoInteractionTechnique::getDragViewport`; never deleted
    /// by the caller.
    Viewport* getRotationDragViewport() const;
    BOOLEAN processRotationMouseReleasedEvent(const MouseEvent& event);
    BOOLEAN processRotationMouseDraggedEvent(const MouseEvent& event);
    BOOLEAN processRotationMouseClickedEvent(const MouseEvent& event);
    BOOLEAN processRotationMouseMovedEvent(const MouseEvent& event);
    BOOLEAN processScaleKeyPressedEvent(const KeyEvent& event);

    /**
    @return the input gizmo that shows and edits the scale factors of the
    scale gizmo
    */
    /// BORROW (return): result of `ScaleGizmo::getInputGizmo`; never deleted by the caller.
    InputGizmo* getScaleInputGizmo();
    BOOLEAN isScaleInputGizmoKey(const KeyEvent& event);

    /**
    @return the interaction technique that hovers, selects and drags the
    handles of the scale gizmo
    */
    /// BORROW (return): attribute `scaleTechnique`; never deleted by the caller.
    ScaleGizmoInteractionTechnique* getScaleTechnique() const;
    BOOLEAN processScaleMousePressedEvent(const MouseEvent& event);

    /**
    Processes the press of a mouse button over a viewport, starting a scale
    gesture confined to it if the pointer is over a handle.
    @return false (a press never changes the gizmo)
    */
    /// BORROW: `viewportRef`: kept in attribute `dragViewportRef` (see its owner); never deleted
    /// here.
    BOOLEAN processScaleMousePressedEvent(const MouseEvent& event,
                                       Viewport* viewportRef);
    /// BORROW (return): result of `ScaleGizmoInteractionTechnique::getDragViewport`; never deleted
    /// by the caller.
    Viewport* getScaleDragViewport() const;
    BOOLEAN processScaleMouseReleasedEvent(const MouseEvent& event);
    BOOLEAN processScaleMouseDraggedEvent(const MouseEvent& event);
    BOOLEAN processScaleMouseClickedEvent(const MouseEvent& event);
    BOOLEAN processScaleMouseMovedEvent(const MouseEvent& event);
};

#endif
