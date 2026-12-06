#ifndef __OPEN_GL_1_VIEWPORT_SET_RENDERER__
#define __OPEN_GL_1_VIEWPORT_SET_RENDERER__
#include "java/util/TreeMap.h"
class LabelImageProvider;class OpenGL1ViewportWindow;class Viewport;class ViewportSet;
class OpenGL1ViewportSetRenderer { public:class ViewRenderer{public:virtual~ViewRenderer(){};virtual void configureView(OpenGL1ViewportWindow*)=0;virtual void drawView(OpenGL1ViewportWindow*)=0;};OpenGL1ViewportSetRenderer(ViewportSet*,LabelImageProvider*,ViewRenderer*);~OpenGL1ViewportSetRenderer();ViewportSet*getViewportSet()const;OpenGL1ViewportWindow*getWindow(Viewport*);OpenGL1ViewportWindow*getSelectedWindow();void draw(bool);void disposeGlResources();void invalidateGlResources();private:ViewportSet*set;LabelImageProvider*labels;ViewRenderer*renderer;java::TreeMap<Viewport*,OpenGL1ViewportWindow*>windows;void activate(Viewport*);void drawBorder(Viewport*);};
#endif
