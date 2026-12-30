#ifndef __SCN_EDTR_GL1_SCN_RNDRR__
#define __SCN_EDTR_GL1_SCN_RNDRR__
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
class BodyEditFeedbackProvider;class Camera;class Light;class RendererConfiguration;class Scene;class SimpleBody;class SimpleBodyGroup;
class OpenGL1SceneRenderer{public:static void drawBody(SimpleBody*,Camera*,const ArrayList<Light*>*,RendererConfiguration*);static void drawBodyGroup(SimpleBodyGroup*,Camera*,const ArrayList<Light*>*,RendererConfiguration*);static void draw(Scene*,BodyEditFeedbackProvider*);static void drawEditorOverlays(Scene*,BodyEditFeedbackProvider*);private:static void drawBody(SimpleBody*,const Matrix4x4d&,Camera*,const ArrayList<Light*>*,RendererConfiguration*);static void drawLightsAndDebugEntities(Scene*);};
#endif
