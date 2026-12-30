#include <cmath>

#include <glad/gl.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerCornerLabel.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LabelCanvas.h"
#include "model/DebuggerModel.h"
#include "render/Jogl4DebuggerHudRenderer.h"

const int Jogl4DebuggerHudRenderer::HUD_HEIGHT = 64;
const int Jogl4DebuggerHudRenderer::HUD_LEFT = 16;
const int Jogl4DebuggerHudRenderer::HUD_BASELINE = 42;
const int Jogl4DebuggerHudRenderer::LABEL_HEIGHT = 24;
const int Jogl4DebuggerHudRenderer::LABEL_PADDING = 6;
const int Jogl4DebuggerHudRenderer::LABEL_BASELINE = 17;
const int Jogl4DebuggerHudRenderer::LABEL_OFFSET = 8;
const int Jogl4DebuggerHudRenderer::MAX_LABELS = 64;
/// Java: `new Font("SansSerif", Font.BOLD, 20)`
const int Jogl4DebuggerHudRenderer::HUD_FONT_SIZE = 20;
/// Java: `new Font("SansSerif", Font.BOLD, 16)`
const int Jogl4DebuggerHudRenderer::LABEL_FONT_SIZE = 16;

/// Java: `new Color(0xb0, 0x00, 0x00)`
static const int LABEL_EMPHASIZED[3] = {0xb0, 0x00, 0x00};

Jogl4DebuggerHudRenderer::HudText::HudText(const java::String& key,
    OpenGL4LabelCanvas* image)
    : key(key), image(image)
{
}

Jogl4DebuggerHudRenderer::HudText::~HudText()
{
    delete image;
}

Jogl4DebuggerHudRenderer::Jogl4DebuggerHudRenderer(DebuggerModel* model,
    LabelImageProvider* labels)
    : model(model), labelProvider(labels), top(nullptr), bottom(nullptr)
{
}

Jogl4DebuggerHudRenderer::~Jogl4DebuggerHudRenderer()
{
    delete top;
    delete bottom;
    for ( std::map<std::string, HudText*>::iterator i = labels.begin();
          i != labels.end(); ++i ) {
        delete i->second;
    }
}

void Jogl4DebuggerHudRenderer::init()
{
    // HUD images are painted when their texts are first drawn.
}

void Jogl4DebuggerHudRenderer::updateViewportSize(int /*width*/, int /*height*/)
{
    // HUD images are painted again when their size changes.
}

void Jogl4DebuggerHudRenderer::draw(const Md2ViewerSelectionGeometry* selection)
{
    if ( model == nullptr ) {
        return;
    }

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int x = viewport[0];
    int y = viewport[1];
    int width = java::Math::max(1, (int)viewport[2]);
    int height = java::Math::max(1, (int)viewport[3]);
    int stripHeight = java::Math::min(HUD_HEIGHT, height);

    if ( selection != nullptr ) {
        model->camera.updateVectors();
        const java::ArrayList<Md2ViewerCornerLabel>& corners = selection->getCorners();
        for ( long i = 0; i < corners.size(); i++ ) {
            const Md2ViewerCornerLabel& corner = corners.get(i);
            drawLabel(x, y, width, height, corner.getPosition(),
                corner.getText(), corner.isEmphasized());
        }
        bottom = strip(bottom, width, stripHeight,
            selection->getDescription(), "");
        drawImage(bottom->image, x, y);
    }
    top = strip(top, width, stripHeight, animationMessage(),
        selectedObjectMessage());
    drawImage(top->image, x, y + height - stripHeight);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void Jogl4DebuggerHudRenderer::dispose()
{
    unload(top);
    unload(bottom);
    clearLabels();
    delete top;
    delete bottom;
    top = nullptr;
    bottom = nullptr;
}

java::String Jogl4DebuggerHudRenderer::animationMessage() const
{
    Md2Mesh* md2Mesh = model->md2Mesh;
    int totalAnimations = java::Math::max(1, md2Mesh->getMaxAnimationInd() + 1);
    int selectedAnimation = java::Math::min(md2Mesh->getCurrentAnimationInd() + 1,
        totalAnimations);
    java::String animationName = md2Mesh->getNumFrames() > 0 ?
        md2Mesh->getAnimationName(md2Mesh->getCurrentAnimationInd()) : java::String("");
    return java::String("Selected animation [1, 2]: ") +
        java::String::valueOf(selectedAnimation) + "/" +
        java::String::valueOf(totalAnimations) + " " + animationName.toUpperCase();
}

java::String Jogl4DebuggerHudRenderer::selectedObjectMessage() const
{
    return java::String("Selected object to move with XYZ [3, 4]: ") +
        (model->selectedObject < 0 ? java::String("Camera") :
         java::String("Light ") + java::String::valueOf(model->selectedObject + 1));
}

Jogl4DebuggerHudRenderer::HudText* Jogl4DebuggerHudRenderer::strip(
    HudText* current, int width, int height, const java::String& left,
    const java::String& right)
{
    java::String key = java::String::valueOf(width) + "x" +
        java::String::valueOf(height) + "|" + left + "|" + right;
    if ( current != nullptr && current->key.equals(key) ) {
        return current;
    }
    unload(current);
    delete current;
    OpenGL4LabelCanvas* g = new OpenGL4LabelCanvas(labelProvider, width, height);
    g->clear(width, height);
    fillRect(g, 0, 0, width, height, 0, 0, 0);
    g->setColor(ColorRgb(1, 1, 1));
    g->setFontSize(HUD_FONT_SIZE);
    g->drawString(left, HUD_LEFT, HUD_BASELINE);
    int rightX = java::Math::max(HUD_LEFT, width - HUD_LEFT - g->stringWidth(right));
    g->drawString(right, rightX, HUD_BASELINE);
    return new HudText(key, g);
}

void Jogl4DebuggerHudRenderer::drawLabel(int x, int y, int width, int height,
    const Vector3Dd& position, const java::String& text, bool emphasized)
{
    Vector3Dd pixel;
    if ( !model->camera.projectPoint(position, &pixel) ) {
        return;
    }
    HudText* hudLabel = label(text, emphasized);
    int left = (int)std::lround(pixel.x()) + LABEL_OFFSET;
    int labelBottom = height - (int)std::lround(pixel.y()) + LABEL_OFFSET;
    if ( left + hudLabel->image->getWidth() > width ||
         labelBottom + hudLabel->image->getHeight() > height ) {
        return;
    }
    drawImage(hudLabel->image, x + left, y + labelBottom);
}

Jogl4DebuggerHudRenderer::HudText* Jogl4DebuggerHudRenderer::label(
    const java::String& text, bool emphasized)
{
    java::String key = java::String(emphasized ? "!" : " ") + text;
    std::string mapKey(key.c_str());
    std::map<std::string, HudText*>::iterator cached = labels.find(mapKey);
    if ( cached != labels.end() ) {
        return cached->second;
    }
    if ( (int)labels.size() >= MAX_LABELS ) {
        clearLabels();
    }
    OpenGL4LabelCanvas* g = new OpenGL4LabelCanvas(labelProvider, 1, 1);
    g->setFontSize(LABEL_FONT_SIZE);
    int width = g->stringWidth(text) + 2 * LABEL_PADDING;
    int height = LABEL_HEIGHT;
    g->clear(width, height);
    if ( emphasized ) {
        fillRect(g, 0, 0, width, height, LABEL_EMPHASIZED[0],
            LABEL_EMPHASIZED[1], LABEL_EMPHASIZED[2]);
    }
    else {
        fillRect(g, 0, 0, width, height, 0, 0, 0);
    }
    g->setColor(ColorRgb(1, 1, 1));
    g->drawString(text, LABEL_PADDING, LABEL_BASELINE);
    HudText* hudLabel = new HudText(key, g);
    labels[mapKey] = hudLabel;
    return hudLabel;
}

void Jogl4DebuggerHudRenderer::clearLabels()
{
    for ( std::map<std::string, HudText*>::iterator i = labels.begin();
          i != labels.end(); ++i ) {
        unload(i->second);
        delete i->second;
    }
    labels.clear();
}

void Jogl4DebuggerHudRenderer::drawImage(OpenGL4LabelCanvas* image, int x, int y)
{
    glViewport(x, y, image->getWidth(), image->getHeight());
    image->draw();
}

void Jogl4DebuggerHudRenderer::unload(HudText* text)
{
    if ( text != nullptr ) {
        text->image->unload();
    }
}

/**
Java: `Graphics2D.fillRect` with an opaque color; rows are counted from the
top.
*/
void Jogl4DebuggerHudRenderer::fillRect(OpenGL4LabelCanvas* g, int x, int y,
    int width, int height, int r, int gr, int b)
{
    RGBAImageUncompressed* image = g->getImage();
    int x0 = java::Math::max(0, x);
    int y0 = java::Math::max(0, y);
    int x1 = java::Math::min(image->getXSize(), x + width);
    int y1 = java::Math::min(image->getYSize(), y + height);
    for ( int j = y0; j < y1; j++ ) {
        for ( int i = x0; i < x1; i++ ) {
            image->putPixel(i, j, (char)r, (char)gr, (char)b, (char)255);
        }
    }
}
