#include "java/util/TreeMap.txx"
#include <glad/gl.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo3DDrawListRenderer.h"
#include "vsdk/toolkit/render/viewport/ViewportDecorationPainter.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ViewportSetRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ViewportWindow.h"
OpenGL4ViewportSetRenderer::OpenGL4ViewportSetRenderer(ViewportSet*s,LabelImageProvider*l,ViewRenderer*r):set(s),labels(l),renderer(r){}OpenGL4ViewportSetRenderer::~OpenGL4ViewportSetRenderer(){{java::ArrayList<OpenGL4ViewportWindow*> w=windows.values();for(long i=0;i<w.size();i++)delete w.get(i);}}ViewportSet*OpenGL4ViewportSetRenderer::getViewportSet()const{return set;}OpenGL4ViewportWindow*OpenGL4ViewportSetRenderer::getWindow(Viewport*v){if(!v)return 0;if(!windows.putIfAbsent(v, (OpenGL4ViewportWindow*)nullptr))windows.put(v, new OpenGL4ViewportWindow(set,v,labels));return windows.putIfAbsent(v, (OpenGL4ViewportWindow*)nullptr);}OpenGL4ViewportWindow*OpenGL4ViewportSetRenderer::getSelectedWindow(){return getWindow(set->getSelectedViewport());}void OpenGL4ViewportSetRenderer::activate(Viewport*v){v->updatePixelArea(set->getSizeXInPixels(),set->getSizeYInPixels());glViewport(v->getPixelStartX(),v->getPixelStartY(),v->getPixelSizeX(),v->getPixelSizeY());}
/**
Draws the line bordering a viewport, in a highlight color if the viewport is
the selected one (see `ViewportDecorationPainter::paintBorder`).
PRE: glViewport is set to the full set area.
*/
void OpenGL4ViewportSetRenderer::drawBorder(Viewport* v)
{
    Gizmo3DDrawList border;

    ViewportDecorationPainter::paintBorder(&border, set, v);
    if ( border.getPrimitives().size() == 0 ) {
        return;
    }
    glDisable(GL_DEPTH_TEST);
    OpenGL4Gizmo3DDrawListRenderer::draw(border, Matrix4x4d::identityMatrix());
    glEnable(GL_DEPTH_TEST);
}
void OpenGL4ViewportSetRenderer::draw(bool full){const java::ArrayList<Viewport*>&v=set->getViewports();if(!full||set->countActiveViewports()!=1)for(long i=0;i<v.size();i++)drawBorder(v.get(i));for(long i=0;i<v.size();i++){Viewport*x=v.get(i);if(!x->isActive())continue;if(full&&set->countActiveViewports()==1&&!set->isSelected(x))continue;activate(x);OpenGL4ViewportWindow*w=getWindow(x);if(w->isSelected())renderer->configureView(w);renderer->drawView(w);w->drawTitle();}}void OpenGL4ViewportSetRenderer::disposeGlResources(){{java::ArrayList<OpenGL4ViewportWindow*> w=windows.values();for(long i=0;i<w.size();i++)w.get(i)->disposeGlResources();}}void OpenGL4ViewportSetRenderer::invalidateGlResources(){{java::ArrayList<OpenGL4ViewportWindow*> w=windows.values();for(long i=0;i<w.size();i++)w.get(i)->invalidateGlResources();}}
