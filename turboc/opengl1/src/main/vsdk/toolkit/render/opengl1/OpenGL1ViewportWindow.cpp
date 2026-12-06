#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/render/LabelImageProvider.h"
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.h"
#include "vsdk/toolkit/render/viewport/ViewportDecorationPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ViewportWindow.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1CameraControlGizmoRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.h"

OpenGL1ViewportWindow::OpenGL1ViewportWindow(ViewportSet* set,
    Viewport* viewport, LabelImageProvider* labels)
    : set(set), viewport(viewport), labels(labels),
      titleOverlay(new OpenGL1Gizmo2DDrawListRenderer(labels)),
      referenceFrameOverlay(new OpenGL1Gizmo2DDrawListRenderer(labels)),
      translateGizmoOverlay(new OpenGL1Gizmo2DDrawListRenderer(labels)),
      rotateGizmoOverlay(new OpenGL1Gizmo2DDrawListRenderer(labels)),
      inputGizmoOverlay(new OpenGL1Gizmo2DDrawListRenderer(labels)),
      cameraControlGizmoOverlay(new OpenGL1Gizmo2DDrawListRenderer(labels))
{
}

OpenGL1ViewportWindow::~OpenGL1ViewportWindow()
{
    delete referenceFrameOverlay;
    delete translateGizmoOverlay;
    delete rotateGizmoOverlay;
    delete inputGizmoOverlay;
    delete cameraControlGizmoOverlay;
    delete titleOverlay;
}

Viewport* OpenGL1ViewportWindow::getViewport() const
{
    return viewport;
}

int OpenGL1ViewportWindow::getRenderMode() const
{
    return viewport->getRenderMode();
}

int OpenGL1ViewportWindow::getViewportStartX() const
{
    return viewport->getPixelStartX();
}

int OpenGL1ViewportWindow::getViewportStartY() const
{
    return viewport->getPixelStartY();
}

int OpenGL1ViewportWindow::getViewportSizeX() const
{
    return viewport->getPixelSizeX();
}

int OpenGL1ViewportWindow::getViewportSizeY() const
{
    return viewport->getPixelSizeY();
}

BOOLEAN OpenGL1ViewportWindow::isSelected() const
{
    return set->isSelected(viewport);
}

BOOLEAN OpenGL1ViewportWindow::isActive() const
{
    return viewport->isActive();
}

Camera* OpenGL1ViewportWindow::getCamera() const
{
    return viewport->getActiveCamera();
}

RendererConfiguration* OpenGL1ViewportWindow::getRendererConfiguration() const
{
    return viewport->getRendererConfiguration();
}

void OpenGL1ViewportWindow::toggleGrid()
{
    viewport->toggleGrid();
}

void OpenGL1ViewportWindow::drawReferenceBase()
{
    ViewportElementScaler* elementScaler = set->getElementScaler();

    referenceFrameGizmo.applyScale(elementScaler);

    Matrix4x4d cameraRotation = getCamera()->getRotation();
    Gizmo2DDrawList labelList;

    OpenGL1Gizmo3DDrawListRenderer::drawReferenceFrameGizmo(
        &referenceFrameGizmo, cameraRotation, viewport->getPixelStartX(),
        viewport->getPixelStartY());
    if ( labels != NULL ) {
        ReferenceFrameGizmo2DPainter::paintLabels(&labelList,
            &referenceFrameGizmo, cameraRotation, viewport->getPixelSizeY(),
            elementScaler);
        drawOverlay(referenceFrameOverlay, labelList);
    }
}

void OpenGL1ViewportWindow::drawOverlay(
    OpenGL1Gizmo2DDrawListRenderer* overlay, const Gizmo2DDrawList& list)
{
    overlay->draw(list, viewport->getPixelStartX(), viewport->getPixelStartY(),
        viewport->getPixelSizeX(), viewport->getPixelSizeY(),
        set->getSizeXInPixels(), set->getSizeYInPixels());
}

void OpenGL1ViewportWindow::drawGrid()
{
    if ( !viewport->isShowGrid() || getCamera() == NULL ) {
        return;
    }
    Gizmo3DDrawList grid;

    ViewportDecorationPainter::paintGrid(&grid, getCamera());
    glEnable(GL_DEPTH_TEST);
    OpenGL1Gizmo3DDrawListRenderer::draw(grid,
        getCamera()->calculateProjectionMatrix());
}

/**
Draws the title of the viewport at its upper left corner (see
`ViewportDecorationPainter::paintTitle`).
*/
void OpenGL1ViewportWindow::drawTitle()
{
    if ( labels == NULL ) {
        return;
    }
    Gizmo2DDrawList titleList;

    ViewportDecorationPainter::paintTitle(&titleList, set, viewport,
        titleOverlay->getLabelImageCache());
    drawOverlay(titleOverlay, titleList);
}

void OpenGL1ViewportWindow::drawCameraControlGizmo(CameraControlGizmo* gizmo)
{
    ViewportElementScaler* elementScaler = set->getElementScaler();
    Gizmo2DDrawList labelList;

    OpenGL1CameraControlGizmoRenderer::draw(gizmo,
        viewport->getPixelStartX(), viewport->getPixelStartY(),
        viewport->getPixelSizeY(), (float)elementScaler->scaleLength(1.0));
    if ( labels != NULL ) {
        CameraControlGizmo2DPainter::paintLabels(&labelList, gizmo,
                                                 elementScaler);
        drawOverlay(cameraControlGizmoOverlay, labelList);
    }
}

void OpenGL1ViewportWindow::drawLabelsForTranslateGizmo(TranslateGizmo* gizmo)
{
    if ( labels == NULL ) {
        return;
    }
    Gizmo2DDrawList labelList;

    TranslateGizmo2DPainter::paintLabels(&labelList, gizmo, getCamera(),
                                         set->getElementScaler());
    drawOverlay(translateGizmoOverlay, labelList);
}

void OpenGL1ViewportWindow::drawLabelForRotateGizmoArc(RotateGizmo* gizmo)
{
    if ( labels == NULL ) {
        return;
    }
    Gizmo2DDrawList labelList;

    RotateGizmo2DPainter::paintArcLabel(&labelList, gizmo, getCamera(),
                                        set->getElementScaler());
    drawOverlay(rotateGizmoOverlay, labelList);
}

void OpenGL1ViewportWindow::drawInputGizmo(InputGizmo* gizmo)
{
    if ( labels == NULL || gizmo == NULL ) {
        return;
    }
    Gizmo2DDrawList list;

    InputGizmo2DPainter::paint(&list, gizmo, viewport->getPixelSizeX(),
        viewport->getPixelSizeY(), set->getElementScaler(),
        *inputGizmoOverlay->getLabelImageCache());
    drawOverlay(inputGizmoOverlay, list);
}

void OpenGL1ViewportWindow::disposeGlResources()
{
    referenceFrameOverlay->disposeGlResources();
    translateGizmoOverlay->disposeGlResources();
    rotateGizmoOverlay->disposeGlResources();
    inputGizmoOverlay->disposeGlResources();
    cameraControlGizmoOverlay->disposeGlResources();
    titleOverlay->disposeGlResources();
}

void OpenGL1ViewportWindow::invalidateGlResources()
{
    referenceFrameOverlay->invalidateGlResources();
    translateGizmoOverlay->invalidateGlResources();
    rotateGizmoOverlay->invalidateGlResources();
    inputGizmoOverlay->invalidateGlResources();
    cameraControlGizmoOverlay->invalidateGlResources();
    titleOverlay->invalidateGlResources();
}
