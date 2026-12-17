#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomBspNodeRenderer.h"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.h"

OpenGL1DoomBspNodeRenderer::OpenGL1DoomBspNodeRenderer(
    LabelImageProvider* provider)
    : labelRenderer(provider), solids(), labels()
{
}

void OpenGL1DoomBspNodeRenderer::draw(
    Camera* camera, long index, BOOLEAN root, const DoomBspNode& node,
    const DoomBspPartitionLine* partition, double height,
    const ColorRgb* rightColor, const ColorRgb* leftColor)
{
    camera->updateVectors();
    solids.clear();
    labels.clear();
    DoomBspNodePainter::paintNode(&solids, node, partition, height, *camera,
        rightColor, leftColor);
    DoomBspNodePainter::paintLabels(&labels, index, root, node, height,
        camera, rightColor, leftColor);
    const GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_DEPTH_TEST);
    OpenGL1Gizmo3DDrawListRenderer::draw(solids,
        camera->calculateProjectionMatrix());
    if ( depthTestWasEnabled ) {
        glEnable(GL_DEPTH_TEST);
    }
    labelRenderer.draw(labels, 0, 0,
        (int)camera->getViewportXSize(),
        (int)camera->getViewportYSize(), 0, 0);
}

void OpenGL1DoomBspNodeRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
