#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerCornerLabel.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"
#include "model/DebuggerModel.h"
#include "render/OpenGL1DebuggerHudRenderer.h"

enum {
    HUD_HEIGHT = 64,
    HUD_LEFT = 16,
    HUD_FONT_SIZE = 20,
    LABEL_HEIGHT = 24,
    LABEL_PADDING = 6,
    LABEL_FONT_SIZE = 16,
    LABEL_OFFSET = 8
};

OpenGL1DebuggerHudRenderer::OpenGL1DebuggerHudRenderer(DebuggerModel *inModel,
                                                       LabelImageProvider *provider):
    model(inModel), overlay(new OpenGL1Gizmo2DDrawListRenderer(provider)), list(),
    viewportWidth(1), viewportHeight(1)
{
}

OpenGL1DebuggerHudRenderer::~OpenGL1DebuggerHudRenderer()
{
    delete overlay;
}

void
OpenGL1DebuggerHudRenderer::updateViewportSize(int width, int height)
{
    viewportWidth = width > 1 ? width : 1;
    viewportHeight = height > 1 ? height : 1;
}

String
OpenGL1DebuggerHudRenderer::animationMessage() const
{
    Md2Mesh *mesh = model->getMd2Mesh();
    int totalAnimations = mesh->getMaxAnimationInd() + 1;
    int selectedAnimation;
    String animationName;

    if ( totalAnimations < 1 ) {
        totalAnimations = 1;
    }
    selectedAnimation = mesh->getCurrentAnimationInd() + 1;
    if ( selectedAnimation > totalAnimations ) {
        selectedAnimation = totalAnimations;
    }
    if ( mesh->getNumFrames() > 0 ) {
        animationName = mesh->getAnimationName(mesh->getCurrentAnimationInd());
    }
    return String("Selected animation [1, 2]: ") + String::valueOf(selectedAnimation) + "/" +
        String::valueOf(totalAnimations) + " " + animationName.toUpperCase();
}

String
OpenGL1DebuggerHudRenderer::selectedObjectMessage() const
{
    String object("Camera");

    if ( model->selectedObject >= 0 ) {
        object = String("Light ") + String::valueOf(model->selectedObject + 1);
    }
    return String("Selected object to move with XYZ [3, 4]: ") + object;
}

/** A black strip with a text on the left and another on the right */
void
OpenGL1DebuggerHudRenderer::addStrip(int top, int width, int height, const String &left,
                                     const String &right)
{
    LabelImageCache *cache = overlay->getLabelImageCache();
    int textHeight = cache->getTextHeight(HUD_FONT_SIZE);
    int baseline = top + (height + textHeight) / 2;
    int rightX = width - HUD_LEFT - cache->getTextWidth(right, HUD_FONT_SIZE);

    if ( rightX < HUD_LEFT ) {
        rightX = HUD_LEFT;
    }
    list.addOverlayRectangle(0, top, width, height, ColorRgb(0, 0, 0));
    list.addOverlayLabel(HUD_LEFT, baseline, left, ColorRgb(1, 1, 1), HUD_FONT_SIZE,
                         Gizmo2DDrawList::Alignment::LOWER_LEFT);
    if ( !right.isEmpty() ) {
        list.addOverlayLabel(rightX, baseline, right, ColorRgb(1, 1, 1), HUD_FONT_SIZE,
                             Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

/**
A label next to the projection of a vertex; none when the vertex or the
label is out of the viewport.
*/
void
OpenGL1DebuggerHudRenderer::addLabel(int width, int height, const Vector3Dd &position,
                                     const String &text, BOOLEAN emphasized)
{
    LabelImageCache *cache = overlay->getLabelImageCache();
    Vector3Dd pixel;
    ColorRgb background;
    int labelWidth;
    int left;
    int top;

    if ( !model->camera.projectPointUsingRayMethod(position, &pixel) ||
         pixel.x() < 0.0 || pixel.x() > width || pixel.y() < 0.0 || pixel.y() > height ) {
        return;
    }
    labelWidth = cache->getTextWidth(text, LABEL_FONT_SIZE) + 2 * LABEL_PADDING;
    left = (int)(pixel.x() + 0.5) + LABEL_OFFSET;
    top = (int)(pixel.y() + 0.5) - LABEL_OFFSET - LABEL_HEIGHT;
    if ( left + labelWidth > width || top < 0 ) {
        return;
    }
    background = ColorRgb(0, 0, 0);
    if ( emphasized ) {
        background = ColorRgb(0xb0 / 255.0, 0, 0);
    }
    list.addOverlayRectangle(left, top, labelWidth, LABEL_HEIGHT, background);
    list.addOverlayLabel(left + LABEL_PADDING,
                         top + (LABEL_HEIGHT + cache->getTextHeight(LABEL_FONT_SIZE)) / 2,
                         text, ColorRgb(1, 1, 1), LABEL_FONT_SIZE,
                         Gizmo2DDrawList::Alignment::LOWER_LEFT);
}

void
OpenGL1DebuggerHudRenderer::draw(const Md2ViewerSelectionGeometry *selection)
{
    int width = viewportWidth;
    int height = viewportHeight;
    int stripHeight = HUD_HEIGHT < height ? HUD_HEIGHT : height;
    long i;

    list.clear();
    if ( selection != NULL ) {
        model->camera.updateVectors();
        for ( i = 0; i < selection->getCorners().size(); i++ ) {
            const Md2ViewerCornerLabel &corner = selection->getCorners().get(i);
            addLabel(width, height, corner.getPosition(), corner.getText(),
                     corner.isEmphasized());
        }
        addStrip(height - stripHeight, width, stripHeight, selection->getDescription(),
                 String(""));
    }
    addStrip(0, width, stripHeight, animationMessage(), selectedObjectMessage());
    overlay->draw(list, 0, 0, width, height, width, height);
}

void
OpenGL1DebuggerHudRenderer::dispose()
{
    overlay->disposeGlResources();
}
