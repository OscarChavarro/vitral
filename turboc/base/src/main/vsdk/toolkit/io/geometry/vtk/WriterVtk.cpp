#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/WriterCommon.h"
#include "vsdk/toolkit/io/geometry/vtk/WriterVtk.h"


static void line(OutputStream& os, const String& text)
{
    FilePersistenceElement::writeAsciiLine(os, text.c_str());
}

/// BORROW: `meshRef`: valid during the call; never deleted here.
static void exportMesh(OutputStream& os, TriangleMesh* meshRef)
{
    ArrayList<double>& v = meshRef->getVertexPositions();
    ArrayList<double>& n = meshRef->getVertexNormals();
    ArrayList<int>& t = meshRef->getTriangleIndexes();
    long vLength = v.size();
    long tLength = t.size();

    line(os, "DATASET POLYDATA");

    //-----------------------------------------------------------------
    line(os, String("POINTS ") + String::valueOf(vLength/3) +
         " float");
    long i;
    float val;
    for ( i = 0; i < vLength; i++ ) {
        val = (float)(v.get(i)*1000.0);
        FilePersistenceElement::writeFloatBE(os, val);
    }
    line(os, "");

    //-----------------------------------------------------------------
    line(os, String("POLYGONS ") + String::valueOf(tLength / 3) +
         " " + String::valueOf((tLength/3)*4));
    int p = 3;
    for ( i = 0; i < tLength/3; i++ ) {
        FilePersistenceElement::writeLongBE(os, p);
        FilePersistenceElement::writeLongBE(os, t.get(3*i+0));
        FilePersistenceElement::writeLongBE(os, t.get(3*i+1));
        FilePersistenceElement::writeLongBE(os, t.get(3*i+2));
    }
    line(os, "");

    //-----------------------------------------------------------------
    if ( n.size() > 0 ) {
        line(os, String("CELL_DATA ") +
             String::valueOf(tLength / 3));
        line(os, String("POINT_DATA ") +
             String::valueOf(vLength/3));
        line(os, "NORMALS Normals float");
        for ( i = 0; i < vLength/3; i++ ) {
            FilePersistenceElement::writeFloatBE(os, (float)(n.get(3*i+0)));
            FilePersistenceElement::writeFloatBE(os, (float)(n.get(3*i+1)));
            FilePersistenceElement::writeFloatBE(os, (float)(n.get(3*i+2)));
        }
        line(os, "");
    }
    os.flush();
}


void WriterVtk::exportEnvironment(OutputStream& outputStream,
                                  SimpleScene* sceneRef)
{
    // C++ port note: the Java version wraps the stream in a
    // BufferedOutputStream and closes it after the mesh; here the stream is
    // written directly and flushed, and the caller closes it.
    OutputStream& bos = outputStream;

    //-----------------------------------------------------------------
    line(bos, "# vtk DataFile Version 3.0");
    line(bos, "vtk output");
    line(bos, "BINARY");

    //-----------------------------------------------------------------
    ArrayList<SimpleBody*>& objs = sceneRef->getSimpleBodies();
    BOOLEAN exported = FALSE;
    int i;

    for ( i = 0; i < objs.size(); i++ ) {
        /// BORROW: result of `writerMeshOf`; valid in this function; never deleted here.
        TriangleMesh* meshRef = writerMeshOf(objs.get(i)->getGeometry());
        if ( meshRef == NULL ) {
            Logger::reportMessage("WriterVtk", Logger::WARNING,
                "WriterVtk.exportEnvironment",
                "Current writer implementation only supports writing of triangle meshes. Object skipped.");
        }

        //-----------------------------------------------------------------
        if ( meshRef != NULL ) {
            if ( !exported ) {
                exportMesh(bos, meshRef);
                exported = TRUE;
            }
            else {
                Logger::reportMessage("WriterVtk", Logger::WARNING,
                    "WriterVtk.exportEnvironment",
                    "Current writer implementation only supports writing ONE triangle meshes. Only first mesh exported, remaining meshes skipped.");
            }
        }
    }
}
