#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4ScaleGizmoRenderer.h"
void OpenGL4ScaleGizmoRenderer::draw(ScaleGizmo*g,Camera*c){if(!g||!c)return;g->setCamera(c);g->updateGeometryState();RendererConfiguration q;q.setWires(false);java::ArrayList<SimpleBody*>&e=g->getElements();for(long i=0;i<e.size();i++)if(e.get(i))OpenGL4GeometryRenderer::draw(e.get(i)->getGeometry(),c,(const java::ArrayList<Light*>*)0,e.get(i)->getMaterial(),&q,0,0,e.get(i)->getTransformationMatrix());java::ArrayList<ScaleGizmo::ContourSegment>s=g->buildContourSegments();java::ArrayList<float>p,col;for(long i=0;i<s.size();i++){const Vector3Dd&a=s.get(i).start(),&b=s.get(i).end();const ColorRgb&x=s.get(i).color();p.add(a.x());p.add(a.y());p.add(a.z());p.add(b.x());p.add(b.y());p.add(b.z());for(int k=0;k<2;k++){col.add(x.r());col.add(x.g());col.add(x.b());}}OpenGL4LineRenderer::drawLines(c->calculateProjectionMatrix(),p,col,(float)g->getLineWidth());}
