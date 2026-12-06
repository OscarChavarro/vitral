#include <cmath>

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
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/LabelImageProvider.h"
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ViewportWindow.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1CameraControlGizmoRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.h"

OpenGL1ViewportWindow::OpenGL1ViewportWindow(ViewportSet* set,
    Viewport* viewport, LabelImageProvider* labels)
    : set(set), viewport(viewport), labels(labels), titleImage(nullptr),
      titleFontSize(0),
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
    delete titleImage;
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

bool OpenGL1ViewportWindow::isSelected() const
{
    return set->isSelected(viewport);
}

bool OpenGL1ViewportWindow::isActive() const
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
    if ( labels != nullptr ) {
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
    if ( !viewport->isShowGrid() || getCamera() == nullptr ) {
        return;
    }
    java::ArrayList<float> p;
    java::ArrayList<float> c;

    for ( int i = -7; i <= 7; i++ ) {
        float gray = i != 0 ? 0.37f : 0.0f;

        p.add(i); p.add(-7); p.add(0);
        p.add(i); p.add(7); p.add(0);
        p.add(-7); p.add(i); p.add(0);
        p.add(7); p.add(i); p.add(0);
        for ( int k = 0; k < 4; k++ ) {
            c.add(gray); c.add(gray); c.add(gray);
        }
    }
    OpenGL1LineRenderer::drawLines(getCamera()->calculateProjectionMatrix(),
                                   p, c, 1);
}

/**
Draws a label image with its lower left corner at a position of the
surface, in window coordinates, as a textured quad over the whole surface of
the viewport set, clipped to the area of this viewport with the scissor
test. The state changed is restored.
*/
void OpenGL1ViewportWindow::drawLabelImage(RGBAImageUncompressed* image,
    double windowX, double windowY)
{
    if ( image == nullptr ) {
        return;
    }
    GLint currentViewport[4];
    GLint previousScissor[4];

    glGetIntegerv(GL_VIEWPORT, currentViewport);
    int surfaceWidth = set->getSizeXInPixels();
    int surfaceHeight = set->getSizeYInPixels();
    if ( surfaceWidth <= 0 || surfaceHeight <= 0 ) {
        surfaceWidth = currentViewport[0] + currentViewport[2];
        surfaceHeight = currentViewport[1] + currentViewport[3];
    }

    int texture = OpenGL1ImageRenderer::activate(image);
    // As Java Math.round
    float x0 = (float)std::floor(windowX + 0.5);
    float y0 = (float)std::floor(windowY + 0.5);
    float x1 = x0 + image->getXSize();
    float y1 = y0 + image->getYSize();

    // Window coordinates to clip space
    Matrix4x4d toClip = Matrix4x4d::identityMatrix()
        .withVal(0, 0, 2.0 / surfaceWidth).withVal(0, 3, -1.0)
        .withVal(1, 1, 2.0 / surfaceHeight).withVal(1, 3, -1.0);
    float positions[18] = {
        x0, y0, 0,  x1, y0, 0,  x1, y1, 0,
        x0, y0, 0,  x1, y1, 0,  x0, y1, 0
    };
    float uvs[12] = {
        0, 0,  1, 0,  1, 1,
        0, 0,  1, 1,  0, 1
    };
    GLboolean scissorWasEnabled = glIsEnabled(GL_SCISSOR_TEST);
    glGetIntegerv(GL_SCISSOR_BOX, previousScissor);

    glViewport(0, 0, surfaceWidth, surfaceHeight);
    glEnable(GL_SCISSOR_TEST);
    glScissor(viewport->getPixelStartX(), viewport->getPixelStartY(),
              viewport->getPixelSizeX(), viewport->getPixelSizeY());
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float* matrix = toClip.exportToFloatArrayColumnOrder();
    OpenGL1ImageRenderer::drawTexturedQuad(texture, matrix, positions, 6, uvs,
                                           6, 1.0f, 1.0f, 1.0f);
    delete[] matrix;

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glScissor(previousScissor[0], previousScissor[1], previousScissor[2],
              previousScissor[3]);
    if ( !scissorWasEnabled ) {
        glDisable(GL_SCISSOR_TEST);
    }
    glViewport(currentViewport[0], currentViewport[1], currentViewport[2],
               currentViewport[3]);
}

void OpenGL1ViewportWindow::drawTitle()
{
    if ( labels == nullptr ) {
        return;
    }
    updateTitleImage();
    if ( titleImage == nullptr ) {
        return;
    }

    ViewportElementScaler* elementScaler = set->getElementScaler();
    int borderx = elementScaler->scaleSize(BASE_TITLE_BORDER_X);
    int bordery = elementScaler->scaleSize(BASE_TITLE_BORDER_Y);

    // The area of the title (its border included, so it can be easily
    // pointed) is informed to the model, for interaction
    viewport->setTitleArea(0, 0, titleImage->getXSize() + 2*borderx,
                           titleImage->getYSize() + 2*bordery);

    drawLabelImage(titleImage, viewport->getPixelStartX() + borderx,
        viewport->getPixelStartY() + viewport->getPixelSizeY() -
        (titleImage->getYSize() + bordery));
}

/**
The title is given by the viewport set (it follows the active camera and the
language selected by the user), its color is configured in the viewport set
(it depends on whether the viewport is selected) and its size depends on the
screen resolution (see `ViewportElementScaler`), so the image is regenerated
whenever any of them changes.
*/
void OpenGL1ViewportWindow::updateTitleImage()
{
    java::String currentTitle = set->getTitleFor(viewport);
    ColorRgb currentColor = set->getTitleColorFor(viewport);
    int currentFontSize =
        set->getElementScaler()->scaleSize(BASE_TITLE_FONT_SIZE);

    if ( titleImage == nullptr || !currentTitle.equals(title) ||
         currentColor.distance(titleColor) > 0.0 ||
         currentFontSize != titleFontSize ) {
        title = currentTitle;
        titleColor = currentColor;
        titleFontSize = currentFontSize;
        if ( titleImage != nullptr ) {
            OpenGL1ImageRenderer::unload(titleImage);
            delete titleImage;
        }
        titleImage = labels->createLabelImage(title, titleColor,
                                              titleFontSize);
    }
}

void OpenGL1ViewportWindow::drawCameraControlGizmo(CameraControlGizmo* gizmo)
{
    ViewportElementScaler* elementScaler = set->getElementScaler();
    Gizmo2DDrawList labelList;

    OpenGL1CameraControlGizmoRenderer::draw(gizmo,
        viewport->getPixelStartX(), viewport->getPixelStartY(),
        viewport->getPixelSizeY(), (float)elementScaler->scaleLength(1.0));
    if ( labels != nullptr ) {
        CameraControlGizmo2DPainter::paintLabels(&labelList, gizmo,
                                                 elementScaler);
        drawOverlay(cameraControlGizmoOverlay, labelList);
    }
}

void OpenGL1ViewportWindow::drawLabelsForTranslateGizmo(TranslateGizmo* gizmo)
{
    if ( labels == nullptr ) {
        return;
    }
    Gizmo2DDrawList labelList;

    TranslateGizmo2DPainter::paintLabels(&labelList, gizmo, getCamera(),
                                         set->getElementScaler());
    drawOverlay(translateGizmoOverlay, labelList);
}

void OpenGL1ViewportWindow::drawLabelForRotateGizmoArc(RotateGizmo* gizmo)
{
    if ( labels == nullptr ) {
        return;
    }
    Gizmo2DDrawList labelList;

    RotateGizmo2DPainter::paintArcLabel(&labelList, gizmo, getCamera(),
                                        set->getElementScaler());
    drawOverlay(rotateGizmoOverlay, labelList);
}

void OpenGL1ViewportWindow::drawInputGizmo(InputGizmo* gizmo)
{
    if ( labels == nullptr || gizmo == nullptr ) {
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
    if ( titleImage != nullptr ) {
        OpenGL1ImageRenderer::unload(titleImage);
    }
}

void OpenGL1ViewportWindow::invalidateGlResources()
{
    referenceFrameOverlay->invalidateGlResources();
    translateGizmoOverlay->invalidateGlResources();
    rotateGizmoOverlay->invalidateGlResources();
    inputGizmoOverlay->invalidateGlResources();
    cameraControlGizmoOverlay->invalidateGlResources();
    if ( titleImage != nullptr ) {
        OpenGL1ImageRenderer::forget(titleImage);
    }
}
