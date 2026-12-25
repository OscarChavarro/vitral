#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/WriterCommon.h"
#include "vsdk/toolkit/io/geometry/obj/WriterObj.h"

static void line(OutputStream& os, const String& text)
{
    FilePersistenceElement::writeAsciiLine(os, text.c_str());
}

static String d(double value)
{
    return Double::toString(value);
}

/**
The coordinates of the i-th vector of the array, rotated to Y up (0 - y
writes a 0 as 0.0, not -0.0).
*/
static String yUp(const ArrayList<double>& vectors, int i)
{
    return d(vectors.get(3*i)) + " " + d(vectors.get(3*i+2)) + " " +
        d(0.0 - vectors.get(3*i+1));
}

/**
A corner of a face: the number of its vertex, followed by the same number
for its texture coordinates (`n/n`), its normal (`n//n`) or both (`n/n/n`),
as the mesh has them.
*/
static String corner(long number, BOOLEAN withUvs, BOOLEAN withNormals)
{
    String n = String::valueOf(number);
    String result = n;
    if ( withUvs || withNormals ) {
        result += "/";
    }
    if ( withUvs ) {
        result += n;
    }
    if ( withNormals ) {
        result += "/";
        result += n;
    }
    return result;
}

/**
Writes the vertices of the mesh and its object, whose vertex numbers start
after `verticesBefore`.
*/
/// BORROW: `meshRef`: valid during the call; never deleted here.
static void exportMesh(OutputStream& out, TriangleMesh* meshRef,
                long verticesBefore)
{
    int numVertices = meshRef->getNumVertices();
    int numTriangles = meshRef->getNumTriangles();
    ArrayList<double>& positions = meshRef->getVertexPositions();
    ArrayList<double>& normals = meshRef->getVertexNormals();
    ArrayList<double>& uvs = meshRef->getVertexUvs();
    ArrayList<int>& triangles = meshRef->getTriangleIndexes();
    // As Java's null arrays
    BOOLEAN withNormals = normals.size() > 0;
    BOOLEAN withUvs = uvs.size() > 0;
    int i;

    line(out, String("# ") + String::valueOf(numVertices) +
         " vertex positions");
    for ( i = 0; i < numVertices; i++ ) {
        line(out, String("v ") + yUp(positions, i));
    }

    line(out, String("# ") + String::valueOf(numVertices) +
         " vertex texture coordinates");
    for ( i = 0; i < numVertices && withUvs; i++ ) {
        line(out, String("vt ") + d(uvs.get(2*i)) + " " +
             d(uvs.get(2*i+1)));
    }

    line(out, String("# ") + String::valueOf(numVertices) +
         " vertex normals");
    for ( i = 0; i < numVertices && withNormals; i++ ) {
        line(out, String("vn ") + yUp(normals, i));
    }

    line(out, String("# ") + String::valueOf(numTriangles) +
         " triangles");
    line(out, "o NewObject");
    for ( i = 0; i < numTriangles; i++ ) {
        line(out, String("f ") +
             corner(triangles.get(3*i) + verticesBefore + 1, withUvs,
                    withNormals) + " " +
             corner(triangles.get(3*i+1) + verticesBefore + 1, withUvs,
                    withNormals) + " " +
             corner(triangles.get(3*i+2) + verticesBefore + 1, withUvs,
                    withNormals));
    }
}


void WriterObj::exportEnvironment(OutputStream& outputStream,
                                  SimpleScene* sceneRef)
{
    line(outputStream, "# OBJ File generated with VitralSDK.");
    line(outputStream, "# http://sophia.javeriana.edu.co/~ochavarr");

    ArrayList<SimpleBody*>& bodies = sceneRef->getSimpleBodies();
    long verticesBefore = 0;
    long int i;
    for ( i = 0; i < bodies.size(); i++ ) {
        /// BORROW: result of `writerMeshOf`; valid in this function; never deleted here.
        TriangleMesh* meshRef = writerMeshOf(bodies.get(i)->getGeometry());
        if ( meshRef != NULL ) {
            exportMesh(outputStream, meshRef, verticesBefore);
            verticesBefore += meshRef->getNumVertices();
        }
    }
}
