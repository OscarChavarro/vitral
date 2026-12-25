#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Polygon2DRenderer.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MatrixState.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/render/Polygon2DPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
void OpenGL1Polygon2DRenderer::tessBegin(GLenum which, void* userData)
{
    TessCollector* c = (TessCollector*)userData;
    c->mode = which;
    c->pending.clear();
}

void OpenGL1Polygon2DRenderer::tessVertex(void* vertexData, void* userData)
{
    TessCollector* c = (TessCollector*)userData;
    double* v = (double*)vertexData;
    c->pending.add((float)v[0]); c->pending.add((float)v[1]); c->pending.add((float)v[2]);
}

void OpenGL1Polygon2DRenderer::tessEnd(void* userData)
{
    TessCollector* c = (TessCollector*)userData;
    if (c->mode == GL_TRIANGLES) {
        for (long int i = 0; i + 2 < c->pending.size(); i += 3) {
            c->out->add(c->pending.get(i));
            c->out->add(c->pending.get(i + 1));
            c->out->add(c->pending.get(i + 2));
        }
        return;
    }
    if (c->pending.size() < 9) return;
    if (c->mode == GL_TRIANGLE_FAN) {
        float x0 = c->pending.get(0), y0 = c->pending.get(1), z0 = c->pending.get(2);
        for (long int i = 3; i + 5 < c->pending.size(); i += 3) {
            c->out->add(x0); c->out->add(y0); c->out->add(z0);
            c->out->add(c->pending.get(i)); c->out->add(c->pending.get(i+1)); c->out->add(c->pending.get(i+2));
            c->out->add(c->pending.get(i+3)); c->out->add(c->pending.get(i+4)); c->out->add(c->pending.get(i+5));
        }
    }
    else if (c->mode == GL_TRIANGLE_STRIP) {
        for (long int i = 0; i + 8 < c->pending.size(); i += 3) {
            BOOLEAN odd = ((i / 3) % 2) != 0;
            if (!odd) {
                c->out->add(c->pending.get(i)); c->out->add(c->pending.get(i+1)); c->out->add(c->pending.get(i+2));
                c->out->add(c->pending.get(i+3)); c->out->add(c->pending.get(i+4)); c->out->add(c->pending.get(i+5));
                c->out->add(c->pending.get(i+6)); c->out->add(c->pending.get(i+7)); c->out->add(c->pending.get(i+8));
            }
            else {
                c->out->add(c->pending.get(i+3)); c->out->add(c->pending.get(i+4)); c->out->add(c->pending.get(i+5));
                c->out->add(c->pending.get(i)); c->out->add(c->pending.get(i+1)); c->out->add(c->pending.get(i+2));
                c->out->add(c->pending.get(i+6)); c->out->add(c->pending.get(i+7)); c->out->add(c->pending.get(i+8));
            }
        }
    }
}

void OpenGL1Polygon2DRenderer::tessCombine(
    GLdouble coords[3],
    void* [4],
    GLfloat [4],
    void** outData,
    void* userData)
{
    TessCollector* c = (TessCollector*)userData;
    double* nv = new double[3];
    nv[0] = coords[0]; nv[1] = coords[1]; nv[2] = coords[2];
    c->allocs.add(nv);
    *outData = nv;
}

void OpenGL1Polygon2DRenderer::tessError(GLenum, void*) {}

void OpenGL1Polygon2DRenderer::tessellatePolygonToTriangles(Polygon2D* polygon, ArrayList<float>& out)
{
    GLUtesselator* tess = gluNewTess();
    if (!tess) return;
    TessCollector c; c.out = &out;
    gluTessCallback(tess, GLU_TESS_BEGIN_DATA, (void (*)())tessBegin);
    gluTessCallback(tess, GLU_TESS_VERTEX_DATA, (void (*)())tessVertex);
    gluTessCallback(tess, GLU_TESS_END_DATA, (void (*)())tessEnd);
    gluTessCallback(tess, GLU_TESS_COMBINE_DATA, (void (*)())tessCombine);
    gluTessCallback(tess, GLU_TESS_ERROR_DATA, (void (*)())tessError);
    gluTessBeginPolygon(tess, &c);
    long int i;
    for (i = 0; i < polygon->getLoops().size(); ++i) {
        _Polygon2DContour* contour = polygon->getLoops().get(i);
        if (!contour || contour->getVertices().size() < 3) continue;
        gluTessBeginContour(tess);
        for (long int j = 0; j < contour->getVertices().size(); ++j) {
            Vertex2D v = contour->getVertices().get(j);
            double* p = new double[3];
            Vector3Dd s = Polygon2DPainter::toSpace(v.getX(), v.getY());
            p[0] = s.x(); p[1] = s.y(); p[2] = s.z();
            c.allocs.add(p);
            gluTessVertex(tess, p, p);
        }
        gluTessEndContour(tess);
    }
    gluTessEndPolygon(tess);
    gluDeleteTess(tess);
    for (i = 0; i < c.allocs.size(); ++i) delete[] c.allocs.get(i);
}

void OpenGL1Polygon2DRenderer::draw(const Matrix4x4d& mvp, Polygon2D* polygon, RendererConfiguration* quality,
    float fillR, float fillG, float fillB, float lineR, float lineG, float lineB)
{
    if (polygon == 0 || quality == 0) return;

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    OpenGL1MatrixState::push(mvp);

    if (quality->isSurfacesSet()) {
        ArrayList<float> tri3;
        tessellatePolygonToTriangles(polygon, tri3);
        if (tri3.size() >= 9) {
            glColor3f(fillR, fillG, fillB);
            glBegin(GL_TRIANGLES);
            for (long int i = 0; i + 2 < tri3.size(); i += 3) {
                glVertex3f(tri3.get(i), tri3.get(i+1), tri3.get(i+2));
            }
            glEnd();
        }
    }

    Gizmo3DDrawList list;

    Polygon2DPainter::paint(&list, polygon, quality,
        ColorRgb(lineR, lineG, lineB));
    for ( long int i = 0; i < list.getPrimitives().size(); i++ ) {
        const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(i);
        if ( p.getKind() == Gizmo3DDrawList::Kind::LINES ) {
            glLineWidth((float)p.getLineWidth());
            drawVertices(p, GL_LINES);
        }
        else if ( p.getKind() == Gizmo3DDrawList::Kind::POINTS ) {
            glPointSize((float)p.getPointSize());
            drawVertices(p, GL_POINTS);
        }
    }

    OpenGL1MatrixState::pop();
    glPopAttrib();
}

/**
Draws the vertices of a line or point primitive of the painter, each in its
color.
*/
void OpenGL1Polygon2DRenderer::drawVertices(
    const Gizmo3DDrawList::Primitive& p, GLenum primitiveType)
{
    glBegin(primitiveType);
    for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
        const ColorRgb& c = p.getColor(i);
        const Vector3Dd& v = p.getVertex(i);
        glColor3d(c.r(), c.g(), c.b());
        glVertex3d(v.x(), v.y(), v.z());
    }
    glEnd();
}
