package vsdk.toolkit.io.geometry.vtk;

// Java basic classes
import java.util.ArrayList;
import java.io.OutputStream;
import java.io.BufferedOutputStream;

// VSDK Classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

public class WriterVtk extends FilePersistenceElement {

    /// BORROW: `meshRef`: valid during the call.
    private static void
    exportMesh(OutputStream inOutputStream, TriangleMesh meshRef)
        throws Exception
    {
        double v[] = meshRef.getVertexPositions();
        double n[] = meshRef.getVertexNormals();
        int t[] = meshRef.getTriangleIndexes();

        String line;
        writeAsciiLine(inOutputStream, "DATASET POLYDATA");

        //-----------------------------------------------------------------
        line = "POINTS " + (v.length/3) + " float";
        writeAsciiLine(inOutputStream, line);
        int i;
        float val;
        for ( i = 0; i < v.length; i++ ) {
            val = (float)(v[i]*1000.0);
            writeFloatBE(inOutputStream, val);
        }
        writeAsciiLine(inOutputStream, "");

        //-----------------------------------------------------------------
        line = "POLYGONS " + (t.length / 3) + " " + ((t.length/3)*4);
        writeAsciiLine(inOutputStream, line);
        int p = 3;
        for ( i = 0; i < t.length/3; i++ ) {
            writeLongBE(inOutputStream, p);
            writeLongBE(inOutputStream, t[3*i+0]);
            writeLongBE(inOutputStream, t[3*i+1]);
            writeLongBE(inOutputStream, t[3*i+2]);
        }
        writeAsciiLine(inOutputStream, "");

        //-----------------------------------------------------------------
        if ( n != null ) {
            line = "CELL_DATA " + (t.length / 3);
            writeAsciiLine(inOutputStream, line);
            line = "POINT_DATA " + (v.length/3);
            writeAsciiLine(inOutputStream, line);
            line = "NORMALS Normals float";
            writeAsciiLine(inOutputStream, line);
            for ( i = 0; i < v.length/3; i++ ) {
                val = (float)(n[3*i+0]);
                writeFloatBE(inOutputStream, val);
                val = (float)(n[3*i+1]);
                writeFloatBE(inOutputStream, val);
                val = (float)(n[3*i+2]);
                writeFloatBE(inOutputStream, val);
            }
            writeAsciiLine(inOutputStream, "");
        }
        inOutputStream.close();
    }

    /// BORROW: `inSceneRef`: valid during the call.
    public static void
    exportEnvironment(OutputStream inOutputStream, SimpleScene inSceneRef)
        throws Exception
    {
        BufferedOutputStream bos;
        if ( inOutputStream instanceof BufferedOutputStream ) {
            bos = (BufferedOutputStream)inOutputStream;
        }
        else {
            bos = new BufferedOutputStream(inOutputStream);
        }

        //-----------------------------------------------------------------
        writeAsciiLine(bos, "# vtk DataFile Version 3.0");
        writeAsciiLine(bos, "vtk output");
        writeAsciiLine(bos, "BINARY");

        //-----------------------------------------------------------------
        ArrayList<SimpleBody> objs;
        /// BORROW: geometry of an element of `objs`; valid in this method.
        Geometry gRef;
        /// BORROW: `gRef` or its internal mesh; null for other geometries; valid in this method.
        TriangleMesh meshRef;
        boolean exported = false;

        objs = inSceneRef.getSimpleBodies();
        long baseVertexStart = 0;

        int i;
        for ( i = 0; i < objs.size(); i++ ) {

            //-----------------------------------------------------------------
            gRef = objs.get(i).getGeometry();
            meshRef = null;
            if ( gRef instanceof FunctionalExplicitSurface ) {
                meshRef = ((FunctionalExplicitSurface)gRef).getInternalTriangleMesh();
            }
            else if ( gRef instanceof TriangleMesh ) {
                meshRef = (TriangleMesh)gRef;
            }
            else {
                Logger.reportMessage(null, VSDK.WARNING, "WriterVtk.exportEnvironment", "Current writer implementation only supports writing of triangle meshes. Object skipped.");
            }

            //-----------------------------------------------------------------
            if ( meshRef != null ) {
                if ( !exported ) {
                    exportMesh(bos, meshRef);
                    exported = true;
                }
                else {
                    Logger.reportMessage(null, VSDK.WARNING, "WriterVtk.exportEnvironment", "Current writer implementation only supports writing ONE triangle meshes. Only first mesh exported, remaining meshes skipped.");
                }
            }
        }
    }
}
