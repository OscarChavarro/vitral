#include <stddef.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/WriterCommon.h"
#include "vsdk/toolkit/io/geometry/gts/WriterGts.h"


class WriterGtsEdge {
private:
    int from;
    int to;

public:
    WriterGtsEdge() : from(0), to(0) {}

    int getFrom() const { return from; }
    void setFrom(int value) { from = value; }
    int getTo() const { return to; }
    void setTo(int value) { to = value; }
};

class WriterGtsTriangle {
private:
    int point0;
    int point1;
    int point2;

public:
    WriterGtsTriangle() : point0(0), point1(0), point2(0) {}

    int getPoint0() const { return point0; }
    void setPoint0(int value) { point0 = value; }
    int getPoint1() const { return point1; }
    void setPoint1(int value) { point1 = value; }
    int getPoint2() const { return point2; }
    void setPoint2(int value) { point2 = value; }
};

static void line(OutputStream& os, const String& text)
{
    FilePersistenceElement::writeAsciiLine(os, text.c_str());
}

static int addEdge(ArrayList<WriterGtsEdge>& edges, int from, int to)
{
    int i;

    for ( i = 0; i < edges.size(); i++ ) {
        const WriterGtsEdge& e = edges.get(i);
        if ( (e.getFrom() == from && e.getTo() == to) ||
             (e.getFrom() == to && e.getTo() == from) ) {
            return i;
        }
    }

    i = (int)edges.size();
    WriterGtsEdge e;
    e.setFrom(from);
    e.setTo(to);
    edges.add(e);
    return i;
}

/// BORROW: `meshRef`: valid during the call; never deleted here.
static long long exportMesh(OutputStream& os, TriangleMesh* meshRef,
                     long long offset)
{
    int nv = meshRef->getNumVertices();
    int nt = meshRef->getNumTriangles();
    ArrayList<WriterGtsEdge> edges;
    ArrayList<WriterGtsTriangle> triangles;
    int i;

    //- Compute edges -------------------------------------------------
    ArrayList<int>& t = meshRef->getTriangleIndexes();
    for ( i = 0; i < nt; i++ ) {
        WriterGtsTriangle tt;
        tt.setPoint0(addEdge(edges, t.get(3*i), t.get(3*i+1)));
        tt.setPoint1(addEdge(edges, t.get(3*i+1), t.get(3*i+2)));
        tt.setPoint2(addEdge(edges, t.get(3*i+2), t.get(3*i)));
        triangles.add(tt);
    }

    //- Write GTS header ----------------------------------------------
    line(os, String::valueOf(nv) + " " +
         String::valueOf((long)edges.size()) + " " +
         String::valueOf((long)triangles.size()) +
         " GtsSurface GtsFace GtsEdge GtsVertex");

    //- Write vertices ------------------------------------------------
    ArrayList<double>& v = meshRef->getVertexPositions();
    for ( i = 0; i < nv; i++ ) {
        line(os, Double::toString(v.get(3*i)) + " " +
             Double::toString(v.get(3*i+1)) + " " +
             Double::toString(v.get(3*i+2)));
    }

    //- Write edges ---------------------------------------------------
    for ( i = 0; i < edges.size(); i++ ) {
        const WriterGtsEdge& e = edges.get(i);
        line(os, String::valueOf(e.getFrom()+1) + " " +
             String::valueOf(e.getTo()+1));
    }

    //- Write triangles -----------------------------------------------
    for ( i = 0; i < triangles.size(); i++ ) {
        const WriterGtsTriangle& tt = triangles.get(i);
        line(os, String::valueOf(tt.getPoint0()+1) + " " +
             String::valueOf(tt.getPoint1()+1) + " " +
             String::valueOf(tt.getPoint2()+1));
    }

    return offset + nv;
}


void WriterGts::exportEnvironment(OutputStream& outputStream,
                                  SimpleScene* sceneRef)
{
    ArrayList<SimpleBody*>& objs = sceneRef->getSimpleBodies();
    long long baseVertexStart = 0;
    int i;

    for ( i = 0; i < objs.size(); i++ ) {
        /// BORROW: result of `writerMeshOf`; valid in this function; never deleted here.
        TriangleMesh* meshRef = writerMeshOf(objs.get(i)->getGeometry());

        //-----------------------------------------------------------------
        if ( meshRef != NULL ) {
            baseVertexStart += exportMesh(outputStream, meshRef, baseVertexStart);
        }
    }
}
