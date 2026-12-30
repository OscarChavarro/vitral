#include "vsdk/toolkit/gui/camera/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportInteractionTechniques.h"

ViewportInteractionTechniques::ViewportInteractionTechniques(
    Camera* cameraRef, RendererConfiguration* rendererConfigurationRef)
{
    cameraController = new CameraControllerAquynza(cameraRef);
    qualityController =
        new RendererConfigurationController(rendererConfigurationRef);
    translationGizmo = new TranslateGizmo(cameraRef);
    translationTechnique =
        new TranslateGizmoInteractionTechnique(translationGizmo);
    rotateGizmo = new RotateGizmo(cameraRef);
    rotationTechnique = new RotateGizmoInteractionTechnique(rotateGizmo);
    scaleGizmo = new ScaleGizmo(cameraRef);
    scaleTechnique = new ScaleGizmoInteractionTechnique(scaleGizmo);
}

ViewportInteractionTechniques::~ViewportInteractionTechniques()
{
    delete scaleTechnique;
    delete scaleGizmo;
    delete rotationTechnique;
    delete rotateGizmo;
    delete translationTechnique;
    delete translationGizmo;
    delete qualityController;
    delete cameraController;
}

CameraController* ViewportInteractionTechniques::getCameraController() const
{
    return cameraController;
}

RendererConfigurationController*
ViewportInteractionTechniques::getQualityController() const
{
    return qualityController;
}

TranslateGizmo* ViewportInteractionTechniques::getTranslationGizmo() const
{
    return translationGizmo;
}

TranslateGizmoInteractionTechnique*
ViewportInteractionTechniques::getTranslationTechnique() const
{
    return translationTechnique;
}

RotateGizmo* ViewportInteractionTechniques::getRotateGizmo() const
{
    return rotateGizmo;
}

RotateGizmoInteractionTechnique*
ViewportInteractionTechniques::getRotationTechnique() const
{
    return rotationTechnique;
}

ScaleGizmo* ViewportInteractionTechniques::getScaleGizmo() const
{
    return scaleGizmo;
}

void ViewportInteractionTechniques::setCamera(Camera* cameraRef)
{
    cameraController->setCamera(cameraRef);
}

void ViewportInteractionTechniques::setRendererConfiguration(
    RendererConfiguration* rendererConfigurationRef)
{
    qualityController->setRendererConfiguration(rendererConfigurationRef);
}

bool ViewportInteractionTechniques::processCameraKeyPressedEvent(
    const KeyEvent& event)
{
    return cameraController->processKeyPressedEvent(event);
}

bool ViewportInteractionTechniques::processCameraKeyReleasedEvent(
    const KeyEvent& event)
{
    return cameraController->processKeyReleasedEvent(event);
}

bool ViewportInteractionTechniques::processCameraMousePressedEvent(
    const MouseEvent& event)
{
    return cameraController->processMousePressedEvent(event);
}

bool ViewportInteractionTechniques::processCameraMouseReleasedEvent(
    const MouseEvent& event)
{
    return cameraController->processMouseReleasedEvent(event);
}

bool ViewportInteractionTechniques::processCameraMouseClickedEvent(
    const MouseEvent& event)
{
    return cameraController->processMouseClickedEvent(event);
}

bool ViewportInteractionTechniques::processCameraMouseMovedEvent(
    const MouseEvent& event)
{
    return cameraController->processMouseMovedEvent(event);
}

bool ViewportInteractionTechniques::processCameraMouseDraggedEvent(
    const MouseEvent& event)
{
    return cameraController->processMouseDraggedEvent(event);
}

bool ViewportInteractionTechniques::processCameraMouseWheelEvent(
    const MouseEvent& event)
{
    return cameraController->processMouseWheelEvent(event);
}

bool ViewportInteractionTechniques::processQualityKeyPressedEvent(
    const KeyEvent& event)
{
    return qualityController->processKeyPressedEvent(event);
}

InputGizmo* ViewportInteractionTechniques::getTranslationInputGizmo()
{
    return translationGizmo->getInputGizmo();
}

bool ViewportInteractionTechniques::isTranslationInputGizmoKey(
    const KeyEvent& event)
{
    return translationTechnique->isInputGizmoKey(event);
}

bool ViewportInteractionTechniques::processTranslationKeyPressedEvent(
    const KeyEvent& event)
{
    return translationTechnique->processKeyPressedEvent(event);
}

bool ViewportInteractionTechniques::processTranslationMousePressedEvent(
    const MouseEvent& event)
{
    return translationTechnique->processMousePressedEvent(event);
}

bool ViewportInteractionTechniques::processTranslationMousePressedEvent(
    const MouseEvent& event, Viewport* viewportRef)
{
    return translationTechnique->processMousePressedEvent(event, viewportRef);
}

Viewport* ViewportInteractionTechniques::getTranslationDragViewport() const
{
    return translationTechnique->getDragViewport();
}

void ViewportInteractionTechniques::setTranslationCursorWrapEnabled(
    bool enabled)
{
    translationTechnique->setCursorWrapEnabled(enabled);
}

bool ViewportInteractionTechniques::consumeTranslationCursorWarp(
    TranslateGizmoInteractionTechnique::CursorWarp* outWarpRef)
{
    return translationTechnique->consumeCursorWarp(outWarpRef);
}

bool ViewportInteractionTechniques::processTranslationMouseReleasedEvent(
    const MouseEvent& event)
{
    return translationTechnique->processMouseReleasedEvent(event);
}

bool ViewportInteractionTechniques::processTranslationMouseClickedEvent(
    const MouseEvent& event)
{
    return translationTechnique->processMouseClickedEvent(event);
}

bool ViewportInteractionTechniques::processTranslationMouseMovedEvent(
    const MouseEvent& event)
{
    return translationTechnique->processMouseMovedEvent(event);
}

bool ViewportInteractionTechniques::processTranslationMouseDraggedEvent(
    const MouseEvent& event)
{
    return translationTechnique->processMouseDraggedEvent(event);
}

InputGizmo* ViewportInteractionTechniques::getRotationInputGizmo()
{
    return rotateGizmo->getInputGizmo();
}

bool ViewportInteractionTechniques::isRotationInputGizmoKey(
    const KeyEvent& event)
{
    return rotationTechnique->isInputGizmoKey(event);
}

bool ViewportInteractionTechniques::processRotateKeyPressedEvent(
    const KeyEvent& event)
{
    return rotationTechnique->processKeyPressedEvent(event);
}

bool ViewportInteractionTechniques::processRotationMousePressedEvent(
    const MouseEvent& event)
{
    return rotationTechnique->processMousePressedEvent(event);
}

bool ViewportInteractionTechniques::processRotationMousePressedEvent(
    const MouseEvent& event, Viewport* viewportRef)
{
    return rotationTechnique->processMousePressedEvent(event, viewportRef);
}

Viewport* ViewportInteractionTechniques::getRotationDragViewport() const
{
    return rotationTechnique->getDragViewport();
}

bool ViewportInteractionTechniques::processRotationMouseReleasedEvent(
    const MouseEvent& event)
{
    return rotationTechnique->processMouseReleasedEvent(event);
}

bool ViewportInteractionTechniques::processRotationMouseDraggedEvent(
    const MouseEvent& event)
{
    return rotationTechnique->processMouseDraggedEvent(event);
}

bool ViewportInteractionTechniques::processRotationMouseClickedEvent(
    const MouseEvent& event)
{
    return rotationTechnique->processMouseClickedEvent(event);
}

bool ViewportInteractionTechniques::processRotationMouseMovedEvent(
    const MouseEvent& event)
{
    return rotationTechnique->processMouseMovedEvent(event);
}

bool ViewportInteractionTechniques::processScaleKeyPressedEvent(
    const KeyEvent& event)
{
    return scaleTechnique->processKeyPressedEvent(event);
}

InputGizmo* ViewportInteractionTechniques::getScaleInputGizmo()
{
    return scaleGizmo->getInputGizmo();
}

bool ViewportInteractionTechniques::isScaleInputGizmoKey(
    const KeyEvent& event)
{
    return scaleTechnique->isInputGizmoKey(event);
}

ScaleGizmoInteractionTechnique*
ViewportInteractionTechniques::getScaleTechnique() const
{
    return scaleTechnique;
}

bool ViewportInteractionTechniques::processScaleMousePressedEvent(
    const MouseEvent& event)
{
    return scaleTechnique->processMousePressedEvent(event);
}

bool ViewportInteractionTechniques::processScaleMousePressedEvent(
    const MouseEvent& event, Viewport* viewportRef)
{
    return scaleTechnique->processMousePressedEvent(event, viewportRef);
}

Viewport* ViewportInteractionTechniques::getScaleDragViewport() const
{
    return scaleTechnique->getDragViewport();
}

bool ViewportInteractionTechniques::processScaleMouseReleasedEvent(
    const MouseEvent& event)
{
    return scaleTechnique->processMouseReleasedEvent(event);
}

bool ViewportInteractionTechniques::processScaleMouseDraggedEvent(
    const MouseEvent& event)
{
    return scaleTechnique->processMouseDraggedEvent(event);
}

bool ViewportInteractionTechniques::processScaleMouseClickedEvent(
    const MouseEvent& event)
{
    return scaleTechnique->processMouseClickedEvent(event);
}

bool ViewportInteractionTechniques::processScaleMouseMovedEvent(
    const MouseEvent& event)
{
    return scaleTechnique->processMouseMovedEvent(event);
}
