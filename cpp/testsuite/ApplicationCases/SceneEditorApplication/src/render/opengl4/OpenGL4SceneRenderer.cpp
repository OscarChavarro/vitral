#include <glad/gl.h>
#include "java/util/ArrayList.txx"
#include "model/Scene.h"
#include "model/selection/SelectionSet.h"
#include "render/BodyEditFeedbackProvider.h"
#include "render/opengl4/OpenGL4RenderPrimitiveRenderer.h"
#include "render/opengl4/OpenGL4SceneRenderer.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleBodyGroup.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4BackgroundRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LightRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MinMaxRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4SelectionCornersRenderer.h"
void OpenGL4SceneRenderer::drawBody(SimpleBody*b,Camera*c,const java::ArrayList<Light*>*l,RendererConfiguration*q){drawBody(b,Matrix4x4d::identityMatrix(),c,l,q);}void OpenGL4SceneRenderer::drawBody(SimpleBody*b,const Matrix4x4d&p,Camera*c,const java::ArrayList<Light*>*l,RendererConfiguration*q){if(!b)return;Matrix4x4d transform=p.multiply(b->getTransformationMatrix());OpenGL4GeometryRenderer::draw(b->getGeometry(),c,l,b->getMaterial(),q,dynamic_cast<RGBImageUncompressed*>(b->getTexture()),b->getNormalMapRgb(),transform);}

void OpenGL4SceneRenderer::drawBodyGroup(SimpleBodyGroup*g,Camera*c,const java::ArrayList<Light*>*l,RendererConfiguration*q){if(!g||!q)return;RendererConfiguration m=q->clone();m.setSelectionCorners(false);m.setBoundingVolume(false);for(long i=0;i<g->getBodies().size();i++)drawBody(g->getBodies().get(i),g->getTransformationMatrix(),c,l,&m);if(q->isBoundingVolumeSet())OpenGL4MinMaxRenderer::draw(g->getMinMax(),c,g->getTransformationMatrix());if(q->isSelectionCornersSet())OpenGL4SelectionCornersRenderer::draw(g->getMinMax(),c,g->getTransformationMatrix());}
void OpenGL4SceneRenderer::draw(Scene*s,BodyEditFeedbackProvider*e){if(!s)return;s->activateSelectedBackground();OpenGL4BackgroundRenderer::draw(s->scene->getActiveBackground());glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);java::ArrayList<Light*>&l=s->scene->getLights();for(long i=0;i<s->scene->getSimpleBodies().size();i++){RendererConfiguration q=s->qualityTemplate->clone();q.setSelectionCorners(s->selectedThings->isSelected(i));SimpleBody*b=s->scene->getSimpleBodies().get(i);if(s->isHidden(b))continue;drawBody(b,s->activeCamera,&l,&q);if(e&&e->getTarget()==b)OpenGL4RenderPrimitiveRenderer::draw(e->buildEditFeedback(),s->activeCamera,&l,&q);}drawLightsAndDebugEntities(s);}
void OpenGL4SceneRenderer::drawEditorOverlays(Scene*s,BodyEditFeedbackProvider*e){if(!s)return;java::ArrayList<Light*>&l=s->scene->getLights();glEnable(GL_DEPTH_TEST);for(long i=0;i<s->scene->getSimpleBodies().size();i++){RendererConfiguration q=s->qualityTemplate->clone();q.setSurfaces(false);q.setWires(false);q.setPoints(false);q.setSelectionCorners(s->selectedThings->isSelected(i));SimpleBody*b=s->scene->getSimpleBodies().get(i);if(s->isHidden(b))continue;if(q.isSelectionCornersSet()||q.isBoundingVolumeSet()||q.isNormalsSet()||q.isTrianglesNormalsSet())drawBody(b,s->activeCamera,&l,&q);if(e&&e->getTarget()==b)OpenGL4RenderPrimitiveRenderer::draw(e->buildEditFeedback(),s->activeCamera,&l,&q);}drawLightsAndDebugEntities(s);}
void OpenGL4SceneRenderer::drawLightsAndDebugEntities(Scene*s){s->selectedLights->sync();OpenGL4LightRenderer::setScale(s->getLightGizmoScale());for(long i=0;i<s->scene->getLights().size();i++)OpenGL4LightRenderer::draw(s->scene->getLights().get(i),s->activeCamera,LightGizmoStyle::OMNI_BILLBOARD,s->selectedLights->isSelected(i));java::ArrayList<Light*>&l=s->scene->getLights();for(long i=0;i<s->debugThingGroups.size();i++){RendererConfiguration q=s->qualityTemplate->clone();q.setShadingType(RendererConfiguration::SHADING_TYPE_NOLIGHT);q.setSelectionCorners(s->selectedDebugThingGroups->isSelected(i));drawBodyGroup(s->debugThingGroups.get(i),s->activeCamera,&l,&q);}}
