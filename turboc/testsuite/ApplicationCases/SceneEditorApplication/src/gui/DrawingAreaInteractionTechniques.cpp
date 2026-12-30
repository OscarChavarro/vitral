#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmoInteractionTechniques.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmoInteractionTechnique.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportInteractionTechniques.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetInteractionTechniques.h"
#include "model/ApplicationModel.h"
#include "model/DrawingArea.h"
#include "model/Scene.h"
#include "model/selection/ScenePicker.h"
#include "model/selection/SceneSelectionEditor.h"
#include "gui/DrawingAreaInteractionListener.h"
#include "gui/DrawingAreaInteractionTechniques.h"
#include "gui/SelectedBodyMapToggles.h"
#include "gui/history/InteractionEditRecorder.h"
#include "gui/history/UndoRedoInteractionTechnique.h"
#include "model/BodyPlacement.h"

DrawingAreaInteractionTechniques::DrawingAreaInteractionTechniques(
    ApplicationModel* model, DrawingAreaInteractionListener* listener)
    : cameraAnimationFrame(this)
{
    this->model = model;
    this->drawingArea = model->getDrawingArea();
    this->viewportSet = drawingArea->getViewportSet();
    this->scene = model->getScene();
    this->listener = listener;

    selectionEditor = new SceneSelectionEditor(scene);
    scenePicker = new ScenePicker(scene);
    qualitySelection = scene->qualityTemplate;
    interactionTechniques = new ViewportInteractionTechniques(scene->camera,
                                                              qualitySelection);
    viewportSetTechniques = new ViewportSetInteractionTechniques(viewportSet);
    rayGizmoTechniques =
        new RayGizmoInteractionTechniques(model->getRayGizmo());
    mapToggles = new SelectedBodyMapToggles();
    translationGizmo = interactionTechniques->getTranslationGizmo();
    rotateGizmo = interactionTechniques->getRotateGizmo();
    scaleGizmo = interactionTechniques->getScaleGizmo();
    editRecorder = new InteractionEditRecorder(model->getEditHistory(),
                                               viewportSet);
    undoRedoTechnique = new UndoRedoInteractionTechnique(
        model->getEditHistory());
    viewportTitleGesture = FALSE;
    viewportTitleClickConsumed = FALSE;
    cameraControlTechnique = new CameraControlGizmoInteractionTechnique(
        model->getCameraControlGizmo());
    cameraControlViewport = NULL;
    cameraControlClickConsumed = FALSE;
    cameraAnimationRecording = FALSE;
    pointerGestureInCourse = FALSE;
    pointerGestureDragged = FALSE;
}

//= Camera control gizmo ==================================================

/**
Places the camera control gizmo over a viewport (as the renderers do),
controlling its camera.
*/
void DrawingAreaInteractionTechniques::placeCameraControlGizmo(
    Viewport* viewport)
{
    model->getCameraControlGizmo()->placeInViewport(viewport,
        viewportSet->getElementScaler());
}

BOOLEAN DrawingAreaInteractionTechniques::advanceCameraAnimation()
{
    cameraControlTechnique->advanceAnimation(System::nanoTime());
    if ( cameraControlTechnique->isAnimating() ) {
        return TRUE;
    }
    if ( cameraAnimationRecording ) {
        cameraAnimationRecording = FALSE;
        editRecorder->endGesture();
    }
    return FALSE;
}

BOOLEAN DrawingAreaInteractionTechniques::CameraAnimationFrame::getAsBoolean()
{
    return owner->advanceCameraAnimation();
}

/**
Stops the camera animation where it is (other interaction takes the
camera), recording what it did.
*/
void DrawingAreaInteractionTechniques::stopCameraAnimation()
{
    cameraControlTechnique->cancelAnimation();
    if ( cameraAnimationRecording ) {
        cameraAnimationRecording = FALSE;
        editRecorder->endGesture();
    }
}

/**
Lets the camera control gizmo of the selected viewport show what is under
the pointer.
@return true if the pointer is over the gizmo
*/
BOOLEAN DrawingAreaInteractionTechniques::processCameraControlMouseMovedEvent(
    const MouseEvent& event, Viewport* mouseView)
{
    BOOLEAN changed;

    if ( mouseView != NULL && viewportSet->isSelected(mouseView) ) {
        placeCameraControlGizmo(mouseView);
        changed = cameraControlTechnique->processMouseMovedEvent(
            toViewportEvent(event, mouseView));
    }
    else {
        changed = cameraControlTechnique->processMouseExitedEvent();
    }
    if ( changed ) {
        listener->viewRepaintRequested();
    }
    return model->getCameraControlGizmo()->isActive();
}

DrawingAreaInteractionTechniques::~DrawingAreaInteractionTechniques()
{
    delete cameraControlTechnique;
    delete undoRedoTechnique;
    delete editRecorder;
    delete mapToggles;
    delete rayGizmoTechniques;
    delete viewportSetTechniques;
    delete interactionTechniques;
    delete scenePicker;
    delete selectionEditor;
}

ViewportSetInteractionTechniques*
DrawingAreaInteractionTechniques::getViewportSetTechniques() const
{
    return viewportSetTechniques;
}

ViewportInteractionTechniques*
DrawingAreaInteractionTechniques::getInteractionTechniques() const
{
    return interactionTechniques;
}

TranslateGizmo* DrawingAreaInteractionTechniques::getTranslationGizmo() const
{
    return translationGizmo;
}

RotateGizmo* DrawingAreaInteractionTechniques::getRotateGizmo() const
{
    return rotateGizmo;
}

ScaleGizmo* DrawingAreaInteractionTechniques::getScaleGizmo() const
{
    return scaleGizmo;
}

void DrawingAreaInteractionTechniques::setCursorWrapEnabled(BOOLEAN enabled)
{
    interactionTechniques->setTranslationCursorWrapEnabled(enabled);
}

void DrawingAreaInteractionTechniques::activateViewport(Viewport* viewport)
{
    if ( viewport == NULL ) {
        return;
    }

    interactionTechniques->setCamera(viewport->getActiveCamera());
    interactionTechniques->setRendererConfiguration(
        viewport->getRendererConfiguration());
    qualitySelection = viewport->getRendererConfiguration();
}

//= Pointer shape =========================================================

PointerCursor::Value DrawingAreaInteractionTechniques::getModeCursor()
{
    InteractionMode mode = drawingArea->getInteractionMode();

    if ( mode == InteractionMode::CAMERA ) {
        return PointerCursor::CAMERA_ROTATE;
    }

    // Transformation modes show what can be done only if there is
    // something selected to transform
    Vector3Dd centroid;
    if ( !selectionEditor->computeSelectionCentroid(&centroid) ) {
        return PointerCursor::SELECT;
    }
    switch ( mode ) {
      case InteractionMode::TRANSLATE:
        return PointerCursor::TRANSLATE;
      case InteractionMode::ROTATE:
        return PointerCursor::ROTATE;
      case InteractionMode::SCALE:
        return PointerCursor::SCALE;
      default:
        return PointerCursor::SELECT;
    }
}

void DrawingAreaInteractionTechniques::requestCursorForPointer(
    const MouseEvent& event, PointerCursor::Value cursor)
{
    // A normal pointer over the title of a viewport (feedback that it can
    // be clicked), the given one elsewhere
    PointerCursor::Value wanted = cursor;

    if ( viewportSetTechniques->isPointerOverTitle(
             drawingArea->toSurfaceEvent(event)) ) {
        wanted = PointerCursor::VIEWPORT_TITLE;
    }
    listener->cursorRequested(wanted);
}

void DrawingAreaInteractionTechniques::updateModeCursor(
    const MouseEvent& event)
{
    requestCursorForPointer(event, getModeCursor());
}

//= Mouse =================================================================

Viewport* DrawingAreaInteractionTechniques::getViewportAtPointer(
    const MouseEvent& event)
{
    return viewportSetTechniques->findViewportAt(
        drawingArea->toSurfaceEvent(event));
}

Viewport* DrawingAreaInteractionTechniques::getInteractionViewportAtPointer(
    const MouseEvent& event)
{
    // A translation gesture (drag of the gizmo) belongs to the viewport
    // where it started, even if the cursor goes over another one.
    Viewport* dragViewport = getGestureViewport();

    if ( dragViewport != NULL ) {
        return dragViewport;
    }
    return getViewportAtPointer(event);
}

Viewport* DrawingAreaInteractionTechniques::getGestureViewport()
{
    Viewport* dragViewport =
        interactionTechniques->getTranslationDragViewport();

    if ( dragViewport != NULL ) {
        return dragViewport;
    }
    return interactionTechniques->getRotationDragViewport();
}

BOOLEAN DrawingAreaInteractionTechniques::isTranslationGestureConfined()
{
    return getGestureViewport() != NULL;
}

MouseEvent DrawingAreaInteractionTechniques::toViewportEvent(
    const MouseEvent& event, Viewport* viewport)
{
    return viewportSetTechniques->toViewportEvent(
        drawingArea->toSurfaceEvent(event), viewport);
}

void DrawingAreaInteractionTechniques::wrapCursorIfRequested(
    Viewport* viewport)
{
    // Places the pointer as requested by the translation technique when
    // the cursor leaves the viewport of the gesture (infinite drag).
    TranslateGizmoInteractionTechnique::CursorWarp warp;

    if ( !interactionTechniques->consumeTranslationCursorWarp(&warp) ||
         viewport == NULL ) {
        return;
    }
    listener->cursorWarpRequested(
        viewportSet->toSetX(viewport, warp.x()),
        viewportSet->toSetY(viewport, warp.y()));
}

BOOLEAN DrawingAreaInteractionTechniques::MouseTechnique::apply(
    const MouseEvent& e) const
{
    ViewportInteractionTechniques* t = owner->getInteractionTechniques();
    BOOLEAN changed = FALSE;
    switch ( kind ) {
      case ROTATION_PRESSED:
        return t->processRotationMousePressedEvent(e, viewport);
      case SCALE_PRESSED:
        return t->processScaleMousePressedEvent(e, viewport);
      case TRANSLATION_RELEASED:
        return t->processTranslationMouseReleasedEvent(e);
      case ROTATION_RELEASED:
        return t->processRotationMouseReleasedEvent(e);
      case SCALE_RELEASED:
        return t->processScaleMouseReleasedEvent(e);
      case TRANSLATION_CLICKED:
        return t->processTranslationMouseClickedEvent(e);
      case ROTATION_CLICKED:
        return t->processRotationMouseClickedEvent(e);
      case SCALE_CLICKED:
        return t->processScaleMouseClickedEvent(e);
      case TRANSLATION_MOVED:
        return t->processTranslationMouseMovedEvent(e);
      case ROTATION_MOVED:
        return t->processRotationMouseMovedEvent(e);
      case SCALE_MOVED:
        return t->processScaleMouseMovedEvent(e);
      case TRANSLATION_DRAGGED:
        return t->processTranslationMouseDraggedEvent(e);
      case ROTATION_DRAGGED:
        // What the gizmo turns is oriented as the gizmo is
        changed = t->processRotationMouseDraggedEvent(e);
        if ( changed && body != NULL ) {
            owner->applyRotationGizmoToBody(body);
        }
        return changed;
      case SCALE_DRAGGED:
        changed = t->processScaleMouseDraggedEvent(e);
        if ( changed && body != NULL ) {
            owner->applyScaleGizmoToBody(body);
        }
        return changed;
    }
    return FALSE;
}

void DrawingAreaInteractionTechniques::ClickRecording::run()
{
    owner->processMouseClickedEventWithoutRecording(event);
}

BOOLEAN DrawingAreaInteractionTechniques::processTranslationEvent(
    const MouseEvent& event, Viewport* viewport, const Vector3Dd& centroid,
    const MouseTechnique& technique)
{
    // Places the translation gizmo over the selection centroid, seen from
    // the viewport, and lets the technique process the event. If the gizmo
    // moves the selection, it is moved with it.
    if ( viewport == NULL ) {
        return FALSE;
    }
    translationGizmo->setCamera(viewport->getActiveCamera());
    translationGizmo->setTransformationMatrix(
        SceneSelectionEditor::createTranslationGizmoMatrix(centroid));
    if ( technique.apply(toViewportEvent(event, viewport)) ) {
        selectionEditor->applyTranslationToSelectedObjects(centroid,
            translationGizmo->getPosition());
        listener->repaintRequested();
    }
    return TRUE;
}

BOOLEAN DrawingAreaInteractionTechniques::processRotationEvent(
    const MouseEvent& event, Viewport* viewport,
    const MouseTechnique& technique)
{
    // Places the rotation gizmo over the first selected body, seen from the
    // viewport, and lets the technique process the event.
    SimpleBody* body = selectionEditor->getFirstSelectedBody();

    if ( viewport == NULL || body == NULL ) {
        return FALSE;
    }
    rotateGizmo->setCamera(viewport->getActiveCamera());
    rotateGizmo->setTransformationMatrix(
        SceneSelectionEditor::createRotationGizmoMatrix(body));
    if ( technique.apply(toViewportEvent(event, viewport)) ) {
        listener->repaintRequested();
    }
    return TRUE;
}

BOOLEAN DrawingAreaInteractionTechniques::processScaleEvent(
    const MouseEvent& event, Viewport* viewport,
    const MouseTechnique& technique)
{
    // Places the scale gizmo over the first selected body (its frame: the
    // same one the rotation gizmo uses, and its current scale factors), seen
    // from the viewport, and lets the technique process the event.
    SimpleBody* body = selectionEditor->getFirstSelectedBody();

    if ( viewport == NULL || body == NULL ) {
        return FALSE;
    }
    scaleGizmo->setCamera(viewport->getActiveCamera());
    scaleGizmo->setTransformationMatrix(
        SceneSelectionEditor::createRotationGizmoMatrix(body));
    scaleGizmo->setScale(BodyPlacement::editableScale(body));
    if ( technique.apply(toViewportEvent(event, viewport)) ) {
        listener->repaintRequested();
    }
    return TRUE;
}

void DrawingAreaInteractionTechniques::cancelInputGizmoEditing()
{
    // Discards the numbers typed in the boxes of the gizmos, so they show
    // the real state of what the gizmos manipulate again.
    interactionTechniques->getTranslationInputGizmo()->cancelEditing();
    interactionTechniques->getRotationInputGizmo()->cancelEditing();
    interactionTechniques->getScaleInputGizmo()->cancelEditing();
}

void DrawingAreaInteractionTechniques::applyRotationGizmoToBody(
    SimpleBody* body)
{
    // A body with a sheared placement has no rotation to set
    if ( !BodyPlacement::isEditable(body) ) {
        return;
    }
    body->setRotation(rotateGizmo->getTransformationMatrix().withoutTranslation());
}

void DrawingAreaInteractionTechniques::applyScaleGizmoToBody(SimpleBody* body)
{
    // A body with a sheared placement has no scale to set
    if ( !BodyPlacement::isEditable(body) ) {
        return;
    }
    body->setScale(scaleGizmo->getScale());
}

void DrawingAreaInteractionTechniques::processMouseEnteredEvent(
    const MouseEvent& event)
{
    // WARNING / TODO
    // There should be a cameraController.getFutureAction(e) that calculates
    // the proper icon for display ... here an Aquynza operation is
    // assumed and hard-coded
    updateModeCursor(event);
}

void DrawingAreaInteractionTechniques::processMousePressedEvent(
    const MouseEvent& event)
{
    viewportTitleClickConsumed = FALSE;
    cameraControlClickConsumed = FALSE;
    Viewport* mouseView = getViewportAtPointer(event);
    InteractionMode mode = drawingArea->getInteractionMode();

    // Any press takes the camera: a turn in course stops where it is
    stopCameraAnimation();
    // A gesture whose release was lost ends here
    endPointerGesture();
    pointerGestureInCourse = TRUE;
    if ( mouseView == NULL ) {
        return;
    }
    // The gizmo is shown only over the selected viewport
    BOOLEAN selectedBefore = viewportSet->isSelected(mouseView);
    // Everything the gesture changes, up to its release, is one operation
    editRecorder->beginGesture(sceneOperationName(mode));
    viewportSetTechniques->processMousePressedEvent(
        drawingArea->toSurfaceEvent(event));
    activateViewport(mouseView);
    viewportTitleGesture = viewportSetTechniques->isPointerOverTitle(
        drawingArea->toSurfaceEvent(event));
    if ( viewportTitleGesture ) {
        requestCursorForPointer(event, PointerCursor::VIEWPORT_TITLE);
        listener->viewRepaintRequested();
        return;
    }

    // The camera control gizmo has priority over the interaction modes
    if ( selectedBefore ) {
        placeCameraControlGizmo(mouseView);
        if ( cameraControlTechnique->processMousePressedEvent(
                 toViewportEvent(event, mouseView)) ) {
            cameraControlViewport = mouseView;
            listener->cursorRequested(PointerCursor::VIEWPORT_TITLE);
            listener->viewRepaintRequested();
            return;
        }
    }

    //-----------------------------------------------------------------
    // WARNING / TODO
    // There should be a cameraController.getFutureAction(e) that calculates
    // the proper icon for display ... here an Aquynza operation is
    // assumed and hard-coded
    int m = event.getModifiers();
    PointerCursor::Value cursor;

    if ( mode == InteractionMode::CAMERA &&
         (m & MouseEvent::BUTTON1_DOWN_MASK) != 0 ) {
        cursor = PointerCursor::CAMERA_ROTATE;
    }
    else if ( mode == InteractionMode::CAMERA &&
              (m & MouseEvent::BUTTON2_DOWN_MASK) != 0 ) {
        cursor = PointerCursor::CAMERA_TRANSLATE;
    }
    else if ( mode == InteractionMode::CAMERA &&
              (m & MouseEvent::BUTTON3_DOWN_MASK) != 0 ) {
        cursor = PointerCursor::CAMERA_ADVANCE;
    }
    else {
        cursor = getModeCursor();
    }
    requestCursorForPointer(event, cursor);

    //-----------------------------------------------------------------
    if ( mode == InteractionMode::CAMERA &&
         interactionTechniques->processCameraMousePressedEvent(event) ) {
    }
    else if ( mode != InteractionMode::CAMERA ) {
        BOOLEAN composite = (m & MouseEvent::CTRL_DOWN_MASK) != 0;
        MouseEvent viewportEvent = toViewportEvent(event, mouseView);
        Vector3Dd centroid;

        scene->activeCamera = mouseView->getActiveCamera();

        // A press over a gizmo handle grabs the gizmo: the ray selection
        // is skipped, so the whole selected group is kept
        BOOLEAN gizmoGrabbed =
            mode == InteractionMode::TRANSLATE &&
            interactionTechniques->getTranslationTechnique()->isActive() &&
            selectionEditor->computeSelectionCentroid(&centroid);

        if ( mode == InteractionMode::ROTATE ) {
            // The ring under the pointer is found again, as the press
            // could come without a previous movement
            gizmoGrabbed = processRotationEvent(event, mouseView,
                MouseTechnique(this, MouseTechnique::ROTATION_PRESSED, mouseView)) &&
                interactionTechniques->getRotationTechnique()->isActive();
        }
        else if ( mode == InteractionMode::SCALE ) {
            // The handle under the pointer is found again, as the press
            // could come without a previous movement
            gizmoGrabbed = processScaleEvent(event, mouseView,
                MouseTechnique(this, MouseTechnique::SCALE_PRESSED, mouseView)) &&
                interactionTechniques->getScaleTechnique()->isActive();
        }

        if ( !gizmoGrabbed ) {
            // Numbers typed belong to the previous selection
            cancelInputGizmoEditing();
            // The picking ray aims the visual debug ray, but only the
            // IDC_TOOLS_RAY command (or the keypad) shows or hides it
            BOOLEAN rayVisible = model->isWithVisualDebugRay();
            Ray selectedRay = scenePicker->selectObjectWithMouse(
                viewportEvent.getX(), viewportEvent.getY(), composite);
            rayGizmoTechniques->setRay(&selectedRay);
            model->setWithVisualDebugRay(rayVisible);
        }

        if ( selectionEditor->computeSelectionCentroid(&centroid) ) {
            translationGizmo->setCamera(mouseView->getActiveCamera());
            translationGizmo->setTransformationMatrix(
                SceneSelectionEditor::createTranslationGizmoMatrix(centroid));
            // Only the translation gizmo has mouse interaction (a gesture
            // started in other mode would never be ended)
            if ( mode == InteractionMode::TRANSLATE ) {
                interactionTechniques->processTranslationMousePressedEvent(
                    viewportEvent, mouseView);
            }
        }

        reportObjectSelection();

        // The selection may have changed what the pointer can do
        updateModeCursor(event);
    }
    // In camera mode only the camera reacts to a press
    if ( mode == InteractionMode::CAMERA ) {
        listener->viewRepaintRequested();
    }
    else {
        listener->repaintRequested();
    }
}

void DrawingAreaInteractionTechniques::processMouseReleasedEvent(
    const MouseEvent& event)
{
    endPointerGesture();
    if ( cameraControlTechnique->isGestureInCourse() ) {
        processCameraControlMouseReleasedEvent(event);
        return;
    }
    BOOLEAN titleGesture = viewportTitleGesture;
    viewportTitleGesture = FALSE;
    Viewport* mouseView = getInteractionViewportAtPointer(event);
    BOOLEAN confinedGesture = isTranslationGestureConfined();
    InteractionMode mode = drawingArea->getInteractionMode();

    if ( mouseView != NULL && !confinedGesture ) {
        viewportSetTechniques->processMouseReleasedEvent(
            drawingArea->toSurfaceEvent(event));
    }
    activateViewport(mouseView);

    if ( titleGesture ) {
        viewportTitleClickConsumed = TRUE;
        updateModeCursor(event);
        editRecorder->endGesture();
        listener->viewRepaintRequested();
        return;
    }

    // WARNING / TODO
    // There should be a cameraController.getFutureAction(e) that calculates
    // the proper icon for display ... here an Aquynza operation is
    // assumed and hard-coded

    Vector3Dd centroid;
    BOOLEAN withSelection = selectionEditor->computeSelectionCentroid(&centroid);

    updateModeCursor(event);

    if ( mode == InteractionMode::CAMERA &&
         interactionTechniques->processCameraMouseReleasedEvent(event) ) {
        listener->viewRepaintRequested();
    }
    else if ( mode == InteractionMode::TRANSLATE && withSelection ) {
        processTranslationEvent(event, mouseView, centroid,
            MouseTechnique(this, MouseTechnique::TRANSLATION_RELEASED));
    }
    else if ( mode == InteractionMode::ROTATE ) {
        processRotationEvent(event, mouseView,
            MouseTechnique(this, MouseTechnique::ROTATION_RELEASED));
    }
    else if ( mode == InteractionMode::SCALE ) {
        processScaleEvent(event, mouseView,
            MouseTechnique(this, MouseTechnique::SCALE_RELEASED));
    }
    editRecorder->endGesture();
}

/**
Ends the gesture of the camera control gizmo. A click starts the turn of the
camera to a view: its recording ends with the animation.
*/
void DrawingAreaInteractionTechniques::processCameraControlMouseReleasedEvent(
    const MouseEvent& event)
{
    Viewport* viewport = cameraControlViewport;

    cameraControlViewport = NULL;
    viewportTitleGesture = FALSE;
    cameraControlClickConsumed = TRUE;
    placeCameraControlGizmo(viewport);
    cameraControlTechnique->processMouseReleasedEvent(
        toViewportEvent(event, viewport));
    if ( cameraControlTechnique->isAnimating() ) {
        cameraAnimationRecording = TRUE;
        listener->animationRequested(&cameraAnimationFrame);
    }
    else {
        editRecorder->endGesture();
    }
    if ( !model->getCameraControlGizmo()->isActive() ) {
        updateModeCursor(event);
    }
    // The view turns: only the camera changes
    listener->viewRepaintRequested();
}

void DrawingAreaInteractionTechniques::endPointerGesture()
{
    if ( !pointerGestureInCourse ) {
        return;
    }
    pointerGestureInCourse = FALSE;
    if ( pointerGestureDragged ) {
        pointerGestureDragged = FALSE;
        listener->interactiveGestureChanged(FALSE);
        listener->viewRepaintRequested();
    }
}

void DrawingAreaInteractionTechniques::processMouseClickedEvent(
    const MouseEvent& event)
{
    if ( cameraControlClickConsumed ) {
        cameraControlClickConsumed = FALSE;
        return;
    }
    if ( viewportTitleClickConsumed ) {
        viewportTitleClickConsumed = FALSE;
        return;
    }
    InteractionMode mode = drawingArea->getInteractionMode();

    ClickRecording click(this, event);
    editRecorder->record(sceneOperationName(mode), &click);
}

void DrawingAreaInteractionTechniques::processMouseClickedEventWithoutRecording(
    const MouseEvent& event)
{
    Viewport* mouseView = getViewportAtPointer(event);
    InteractionMode mode = drawingArea->getInteractionMode();

    if ( mouseView != NULL ) {
        viewportSetTechniques->processMouseClickedEvent(
            drawingArea->toSurfaceEvent(event));
    }
    activateViewport(mouseView);

    Vector3Dd centroid;
    BOOLEAN withSelection = selectionEditor->computeSelectionCentroid(&centroid);

    if ( mode == InteractionMode::CAMERA &&
         interactionTechniques->processCameraMouseClickedEvent(event) ) {
        listener->repaintRequested();
    }
    else if ( mode == InteractionMode::TRANSLATE && withSelection ) {
        processTranslationEvent(event, mouseView, centroid,
            MouseTechnique(this, MouseTechnique::TRANSLATION_CLICKED));
    }
    else if ( mode == InteractionMode::ROTATE ) {
        processRotationEvent(event, mouseView,
            MouseTechnique(this, MouseTechnique::ROTATION_CLICKED));
    }
    else if ( mode == InteractionMode::SCALE ) {
        processScaleEvent(event, mouseView,
            MouseTechnique(this, MouseTechnique::SCALE_CLICKED));
    }
}

void DrawingAreaInteractionTechniques::processMouseMovedEvent(
    const MouseEvent& event)
{
    Viewport* mouseView = getInteractionViewportAtPointer(event);
    BOOLEAN confinedGesture = isTranslationGestureConfined();
    InteractionMode mode = drawingArea->getInteractionMode();
    BOOLEAN wasOverCameraControl = model->getCameraControlGizmo()->isActive();

    // No button is pressed: a gesture whose release was lost (i.e. taken
    // by a popup menu) is over
    if ( !confinedGesture ) {
        endPointerGesture();
    }

    if ( !confinedGesture &&
         processCameraControlMouseMovedEvent(event, mouseView) ) {
        listener->cursorRequested(PointerCursor::VIEWPORT_TITLE);
        return;
    }
    if ( wasOverCameraControl ) {
        updateModeCursor(event);
    }

    // Moved events can come while dragging the gizmo (i.e. when the cursor
    // is wrapped): the viewport of the gesture keeps on being the one used
    if ( mouseView != NULL && !confinedGesture ) {
        interactionTechniques->setCamera(mouseView->getActiveCamera());
    }

    //-----------------------------------------------------------------
    Vector3Dd centroid;
    BOOLEAN withSelection = selectionEditor->computeSelectionCentroid(&centroid);

    if ( mode == InteractionMode::CAMERA &&
         interactionTechniques->processCameraMouseMovedEvent(event) ) {
        listener->viewRepaintRequested();
    }
    else if ( mode == InteractionMode::TRANSLATE && withSelection ) {
        processTranslationEvent(event, mouseView, centroid,
            MouseTechnique(this, MouseTechnique::TRANSLATION_MOVED));
    }
    else if ( mode == InteractionMode::ROTATE ) {
        processRotationEvent(event, mouseView,
            MouseTechnique(this, MouseTechnique::ROTATION_MOVED));
    }
    else if ( mode == InteractionMode::SCALE ) {
        processScaleEvent(event, mouseView,
            MouseTechnique(this, MouseTechnique::SCALE_MOVED));
    }
}

void DrawingAreaInteractionTechniques::processMouseDraggedEvent(
    const MouseEvent& event)
{
    // A click is not a continuous gesture: it starts when dragging
    if ( pointerGestureInCourse && !pointerGestureDragged ) {
        pointerGestureDragged = TRUE;
        listener->interactiveGestureChanged(TRUE);
    }
    if ( cameraControlTechnique->isGestureInCourse() ) {
        // The gesture belongs to the viewport where it started
        placeCameraControlGizmo(cameraControlViewport);
        if ( cameraControlTechnique->processMouseDraggedEvent(
                 toViewportEvent(event, cameraControlViewport)) ) {
            listener->viewRepaintRequested();
        }
        return;
    }
    Viewport* mouseView = getInteractionViewportAtPointer(event);
    BOOLEAN confinedGesture = isTranslationGestureConfined();
    InteractionMode mode = drawingArea->getInteractionMode();

    // While dragging the gizmo, the pointer over other viewport does not
    // select it
    if ( mouseView != NULL && !confinedGesture ) {
        viewportSetTechniques->processMouseDraggedEvent(
            drawingArea->toSurfaceEvent(event));
    }
    activateViewport(mouseView);

    Vector3Dd centroid;
    BOOLEAN withSelection = selectionEditor->computeSelectionCentroid(&centroid);

    if ( mode == InteractionMode::CAMERA &&
         interactionTechniques->processCameraMouseDraggedEvent(event) ) {
        listener->viewRepaintRequested();
    }
    else if ( mode == InteractionMode::TRANSLATE && withSelection ) {
        if ( processTranslationEvent(event, mouseView, centroid,
                 MouseTechnique(this, MouseTechnique::TRANSLATION_DRAGGED)) ) {
            wrapCursorIfRequested(mouseView);
        }
    }
    else if ( mode == InteractionMode::ROTATE ) {
        SimpleBody* body = selectionEditor->getFirstSelectedBody();

        // What the gizmo turns is oriented as the gizmo is
        processRotationEvent(event, mouseView,
            MouseTechnique(this, MouseTechnique::ROTATION_DRAGGED, NULL, body));
    }
    else if ( mode == InteractionMode::SCALE ) {
        SimpleBody* body = selectionEditor->getFirstSelectedBody();

        processScaleEvent(event, mouseView,
            MouseTechnique(this, MouseTechnique::SCALE_DRAGGED, NULL, body));
    }
}

void DrawingAreaInteractionTechniques::processMouseWheelEvent(
    const MouseEvent& event)
{
    InteractionMode mode = drawingArea->getInteractionMode();

    stopCameraAnimation();
    editRecorder->beginAction();
    try {
        if ( mode == InteractionMode::CAMERA &&
             interactionTechniques->processCameraMouseWheelEvent(event) ) {
            listener->viewRepaintRequested();
        }
    }
    catch ( ... ) {
        editRecorder->endAction(sceneOperationName(mode), TRUE);
        throw;
    }
    editRecorder->endAction(sceneOperationName(mode), TRUE);
}

//= Keyboard ==============================================================

void DrawingAreaInteractionTechniques::processKeyPressedEvent(
    const KeyEvent& event)
{
    InteractionMode mode = drawingArea->getInteractionMode();
    UndoRedoCommand::Value command;

    if ( UndoRedoInteractionTechnique::recognize(event, &command) ) {
        processUndoRedoCommand(command);
        return;
    }
    stopCameraAnimation();
    if ( isControlLetterChord(event) ) {
        // Other Ctrl+letter chords are not commands of the drawing area:
        // the letters alone are, so they must not be taken as them
        return;
    }

    editRecorder->beginAction();
    try {
        processEditionKeyPressedEvent(event);
    }
    catch ( ... ) {
        editRecorder->endAction(keyOperationName(mode, event), TRUE);
        throw;
    }
    editRecorder->endAction(keyOperationName(mode, event), TRUE);
}

void DrawingAreaInteractionTechniques::processEditionKeyPressedEvent(
    const KeyEvent& event)
{
    InteractionMode mode = drawingArea->getInteractionMode();

    if ( rayGizmoTechniques->processKeyPressedEvent(event) ) {
        listener->repaintRequested();
        return;
    }

    if ( (mode == InteractionMode::TRANSLATE ||
          mode == InteractionMode::ROTATE ||
          mode == InteractionMode::SCALE) &&
         processInputGizmoKeyPressedEvent(mode, event) ) {
        listener->repaintRequested();
        return;
    }

    if ( mode == InteractionMode::CAMERA &&
         interactionTechniques->processCameraKeyPressedEvent(event) ) {
    }
    else {
        processModeKeyPressedEvent(mode, event);
    }

    processGlobalKeyPressedEvent(event);

    // Viewport set commands (selection, layout, per-viewport display)
    viewportSetTechniques->processKeyPressedEvent(event);

    processCharacterKeyPressedEvent(event);

    listener->cursorRequested(getModeCursor());
    listener->repaintRequested();
}

BOOLEAN DrawingAreaInteractionTechniques::processInputGizmoKeyPressedEvent(
    InteractionMode mode, const KeyEvent& event)
{
    // Lets the input gizmo of the gizmo of the interaction mode use a key,
    // returning true if it used the key, so it must not be processed as any
    // other command
    if ( mode == InteractionMode::ROTATE ) {
        return processRotationInputGizmoKeyPressedEvent(event);
    }
    if ( mode == InteractionMode::SCALE ) {
        return processScaleInputGizmoKeyPressedEvent(event);
    }
    return processTranslationInputGizmoKeyPressedEvent(event);
}

BOOLEAN DrawingAreaInteractionTechniques::processRotationInputGizmoKeyPressedEvent(
    const KeyEvent& event)
{
    // If the user accepts what was typed, the first selected body takes the
    // orientation the angles say.
    SimpleBody* body = selectionEditor->getFirstSelectedBody();

    if ( body == NULL ) {
        return FALSE;
    }
    rotateGizmo->setTransformationMatrix(
        SceneSelectionEditor::createRotationGizmoMatrix(body));
    if ( !interactionTechniques->isRotationInputGizmoKey(event) ) {
        return FALSE;
    }
    if ( interactionTechniques->processRotateKeyPressedEvent(event) ) {
        applyRotationGizmoToBody(body);
    }
    return TRUE;
}

BOOLEAN DrawingAreaInteractionTechniques::processScaleInputGizmoKeyPressedEvent(
    const KeyEvent& event)
{
    // If the user accepts what was typed, the first selected body takes the
    // scale factors the numbers say.
    SimpleBody* body = selectionEditor->getFirstSelectedBody();

    if ( body == NULL ) {
        return FALSE;
    }
    scaleGizmo->setTransformationMatrix(
        SceneSelectionEditor::createRotationGizmoMatrix(body));
    scaleGizmo->setScale(BodyPlacement::editableScale(body));
    if ( !interactionTechniques->isScaleInputGizmoKey(event) ) {
        return FALSE;
    }
    if ( interactionTechniques->processScaleKeyPressedEvent(event) &&
         BodyPlacement::isEditable(body) ) {
        body->setScale(scaleGizmo->getScale());
    }
    return TRUE;
}

BOOLEAN DrawingAreaInteractionTechniques::processTranslationInputGizmoKeyPressedEvent(
    const KeyEvent& event)
{
    // If the user accepts what was typed, the selection is moved so the
    // gizmo is exactly where the numbers say.
    Vector3Dd centroid;

    if ( !selectionEditor->computeSelectionCentroid(&centroid) ) {
        return FALSE;
    }
    translationGizmo->setTransformationMatrix(
        SceneSelectionEditor::createTranslationGizmoMatrix(centroid));
    if ( !interactionTechniques->isTranslationInputGizmoKey(event) ) {
        return FALSE;
    }
    if ( interactionTechniques->processTranslationKeyPressedEvent(event) ) {
        selectionEditor->applyTranslationToSelectedObjects(centroid,
            translationGizmo->getPosition());
    }
    return TRUE;
}

void DrawingAreaInteractionTechniques::processModeKeyPressedEvent(
    InteractionMode mode, const KeyEvent& event)
{
    // Keys with a meaning that depends on the interaction mode.
    SimpleBody* body;
    Vector3Dd centroid;

    switch ( mode ) {
      case InteractionMode::SELECT:
        if ( event.getUnicodeId() == KeyEvent::KEY_NONE ) {
            if ( event.getKeycode() == KeyEvent::KEY_LEFT ) {
                cancelInputGizmoEditing();
                selectionEditor->selectPrevious();
                reportObjectSelection();
            }
            else if ( event.getKeycode() == KeyEvent::KEY_RIGHT ) {
                cancelInputGizmoEditing();
                selectionEditor->selectNext();
                reportObjectSelection();
            }
        }
        break;
      case InteractionMode::TRANSLATE:
        if ( selectionEditor->computeSelectionCentroid(&centroid) ) {
            translationGizmo->setTransformationMatrix(
                SceneSelectionEditor::createTranslationGizmoMatrix(centroid));
            if ( interactionTechniques->processTranslationKeyPressedEvent(event) ) {
                selectionEditor->applyTranslationToSelectedObjects(centroid,
                    translationGizmo->getPosition());
            }
        }
        break;
      case InteractionMode::ROTATE:
        body = selectionEditor->getFirstSelectedBody();
        if ( body != NULL ) {
            rotateGizmo->setTransformationMatrix(
                SceneSelectionEditor::createRotationGizmoMatrix(body));
            if ( interactionTechniques->processRotateKeyPressedEvent(event) ) {
                applyRotationGizmoToBody(body);
            }
        }
        break;
      case InteractionMode::SCALE:
        body = selectionEditor->getFirstSelectedBody();
        if ( body != NULL ) {
            scaleGizmo->setTransformationMatrix(
                SceneSelectionEditor::createRotationGizmoMatrix(body));
            scaleGizmo->setScale(BodyPlacement::editableScale(body));
            if ( interactionTechniques->processScaleKeyPressedEvent(event) &&
                 BodyPlacement::isEditable(body) ) {
                body->setScale(scaleGizmo->getScale());
            }
        }
        break;
      default:
        break;
    }
}

void DrawingAreaInteractionTechniques::processGlobalKeyPressedEvent(
    const KeyEvent& event)
{
    // Keys with the same meaning in every interaction mode.
    int apparentSize;

    switch ( event.getKeycode() ) {
      case KeyEvent::KEY_ESC:
        listener->closeRequested();
        break;
      case KeyEvent::KEY_EQUALS:
        apparentSize = translationGizmo->getBaseApparentSizeInPixels();
        apparentSize += 10;
        if ( apparentSize > 300 ) apparentSize = 300;
        translationGizmo->setBaseApparentSizeInPixels(apparentSize);
        break;
      case KeyEvent::KEY_MINUS:
        apparentSize = translationGizmo->getBaseApparentSizeInPixels();
        apparentSize -= 20;
        if ( apparentSize < 20 ) apparentSize = 20;
        translationGizmo->setBaseApparentSizeInPixels(apparentSize);
        break;
      case KeyEvent::KEY_DELETE:
        cancelInputGizmoEditing();
        selectionEditor->deleteSelected();
        break;
      case KeyEvent::KEY_F11:
        listener->raytracingRequested();
        break;
      default:
        break;
    }

    if ( interactionTechniques->processQualityKeyPressedEvent(event) ) {
        System::out.println(qualitySelection->toString().c_str());
    }
}

void DrawingAreaInteractionTechniques::processCharacterKeyPressedEvent(
    const KeyEvent& event)
{
    // Keys with a character (letters, digits and symbols).
    if ( event.getUnicodeId() == KeyEvent::KEY_NONE ) {
        return;
    }

    SimpleBody* body;

    switch ( event.getUnicodeId() ) {
      case 'T':
        body = selectionEditor->getFirstSelectedBody();
        if ( body != NULL ) {
            mapToggles->toggleTexture(body);
        }
        break;
      case 'B':
        body = selectionEditor->getFirstSelectedBody();
        if ( body != NULL ) {
            mapToggles->toggleNormalMap(body);
        }
        break;
      case 'h':
        listener->selectorDialogRequested();
        printBodyNames();
        break;
      case 'c':
        switchMode(InteractionMode::CAMERA,
            "Camera mode interaction - drag mouse with different buttons over the scene to change current camera.");
        break;
      case 'q':
        switchMode(InteractionMode::SELECT,
            "Selection mode interaction - click mouse to select objects, LEFT/RIGHT arrow keys to select sequencialy.");
        break;
      case 'w':
        // Alt+w (maximize viewport) is a viewport set command
        if ( (event.getModifierMask() & KeyEvent::MASK_ALT) == 0 ) {
            switchMode(InteractionMode::TRANSLATE,
                "Translation mode interaction - click mouse to select objects, X, Y, Z keys and gizmo to move it.");
        }
        break;
      case 'e':
        switchMode(InteractionMode::ROTATE,
            "Rotation mode interaction - click mouse to select objects, X, Y, Z keys and gizmo to rotate it.");
        break;
      case 'r':
        switchMode(InteractionMode::SCALE,
            "Scale mode interaction - click mouse to select objects, X, Y, Z/ARROWS keys and gizmo to scale it.");
        break;
      default:
        break;
    }
}

void DrawingAreaInteractionTechniques::switchMode(InteractionMode mode,
                                                  const String& message)
{
    listener->statusMessageRequested(message);
    cancelInputGizmoEditing();
    drawingArea->switchInteractionMode(mode);
}

void DrawingAreaInteractionTechniques::printBodyNames()
{
    ArrayList<SimpleBody*>& bodies = scene->scene->getSimpleBodies();
    String name;
    int i;

    for ( i = 0; i < bodies.size(); i++ ) {
        System::out.println((String("Consultando cosa ") +
            String::valueOf(i) + ":").c_str());
        name = bodies.get(i)->getName();
        if ( name.equals("") ) {
            name = "Not named object";
        }
        System::out.println((String("Object: ") + name).c_str());
    }
}

void DrawingAreaInteractionTechniques::processKeyReleasedEvent(
    const KeyEvent& event)
{
    InteractionMode mode = drawingArea->getInteractionMode();
    UndoRedoCommand::Value command;

    if ( UndoRedoInteractionTechnique::recognize(event, &command) ||
         isControlLetterChord(event) ) {
        return;
    }
    editRecorder->beginAction();
    try {
        if ( mode == InteractionMode::CAMERA &&
             interactionTechniques->processCameraKeyReleasedEvent(event) ) {
            listener->repaintRequested();
        }
    }
    catch ( ... ) {
        editRecorder->endAction(sceneOperationName(mode), TRUE);
        throw;
    }
    editRecorder->endAction(sceneOperationName(mode), TRUE);
}

//= Viewport commands =====================================================

BOOLEAN DrawingAreaInteractionTechniques::processViewportCommand(
    const String& command, Viewport* viewport)
{
    BOOLEAN processed;

    editRecorder->beginAction();
    try {
        processed = viewportSetTechniques->processCommand(command, viewport);
    }
    catch ( ... ) {
        editRecorder->endAction(
            sceneOperationName(drawingArea->getInteractionMode()), FALSE);
        throw;
    }
    editRecorder->endAction(
        sceneOperationName(drawingArea->getInteractionMode()), FALSE);
    if ( processed && viewport == viewportSet->getSelectedViewport() ) {
        activateViewport(viewport);
    }
    listener->repaintRequested();
    return processed;
}

//= Undo / redo ===========================================================

void DrawingAreaInteractionTechniques::processUndoRedoCommand(
    UndoRedoCommand::Value command)
{
    Viewport* selectedViewport = viewportSet->getSelectedViewport();

    stopCameraAnimation();
    editRecorder->endGesture();
    // Numbers typed in the gizmo boxes belong to the state before
    cancelInputGizmoEditing();
    UndoRedoInteractionTechnique::Result result =
        undoRedoTechnique->execute(command, selectedViewport);

    if ( result.isDone() ) {
        if ( UndoRedoCommand::isViewportCommand(command) ) {
            // The viewport may be showing other camera now
            activateViewport(selectedViewport);
        }
        else {
            listener->selectionChanged();
        }
    }
    listener->statusMessageRequested(result.message());
    listener->cursorRequested(getModeCursor());
    listener->repaintRequested();
}

BOOLEAN DrawingAreaInteractionTechniques::isControlLetterChord(
    const KeyEvent& event)
{
    return (event.getModifierMask() & KeyEvent::MASK_CTRL) != 0 &&
        event.getKeycode() >= KeyEvent::KEY_A && event.getKeycode() <= KeyEvent::KEY_z;
}

String DrawingAreaInteractionTechniques::sceneOperationName(
    InteractionMode mode)
{
    switch ( mode ) {
      case InteractionMode::TRANSLATE:
        return "Translation";
      case InteractionMode::ROTATE:
        return "Rotation";
      case InteractionMode::SCALE:
        return "Scale";
      default:
        return "Scene edition";
    }
}

String DrawingAreaInteractionTechniques::keyOperationName(
    InteractionMode mode, const KeyEvent& event)
{
    if ( event.getKeycode() == KeyEvent::KEY_DELETE ) {
        return "Deletion";
    }
    return sceneOperationName(mode);
}

//= Selection feedback ====================================================

void DrawingAreaInteractionTechniques::reportObjectSelection()
{
    listener->statusMessageRequested(selectionEditor->describeSelection());
    listener->selectionChanged();
}
