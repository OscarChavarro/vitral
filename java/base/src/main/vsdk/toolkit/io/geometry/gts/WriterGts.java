package vsdk.toolkit.io.geometry.gts;

// Java basic classes
import java.util.ArrayList;
import java.io.OutputStream;

// VSDK Classes
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

class _WriterGtsEdge extends FilePersistenceElement
{
    private int from;
    private int to;

    public int getFrom()
    {
        return from;
    }

    public void setFrom(int from)
    {
        this.from = from;
    }

    public int getTo()
    {
        return to;
    }

    public void setTo(int to)
    {
        this.to = to;
    }
}

class _WriterGtsTriangle extends FilePersistenceElement
{
    private int point0;
    private int point1;
    private int point2;

    public int getPoint0()
    {
        return point0;
    }

    public void setPoint0(int point0)
    {
        this.point0 = point0;
    }

    public int getPoint1()
    {
        return point1;
    }

    public void setPoint1(int point1)
    {
        this.point1 = point1;
    }

    public int getPoint2()
    {
        return point2;
    }

    public void setPoint2(int point2)
    {
        this.point2 = point2;
    }
}

public class WriterGts extends FilePersistenceElement {

    private static int
    addEdge(ArrayList<_WriterGtsEdge> edges, int from, int to)
    {
        _WriterGtsEdge e;
        int i;

        for ( i = 0; i < edges.size(); i++ ) {
            e = edges.get(i);
            if ( (e.getFrom() == from && e.getTo() == to) ||
                 (e.getFrom() == to && e.getTo() == from) ) {
                return i;
            }
        }

        i = edges.size();
        e = new _WriterGtsEdge();
        e.setFrom(from);
        e.setTo(to);
        edges.add(e);
        return i;
    }

    /// BORROW: `meshRef`: valid during the call.
    private static long
    exportMesh(OutputStream inOutputStream, TriangleMesh meshRef, long offset)
        throws Exception
    {
        int nv = meshRef.getNumVertices();
        int nt = meshRef.getNumTriangles();
        ArrayList<_WriterGtsEdge> edges;
        ArrayList<_WriterGtsTriangle> triangles;
        edges = new ArrayList<_WriterGtsEdge>();
        triangles = new ArrayList<_WriterGtsTriangle>();
        _WriterGtsEdge e;
        _WriterGtsTriangle tt;
        int i;

        //- Compute edges -------------------------------------------------
        int t[] = meshRef.getTriangleIndexes();
        for ( i = 0; i < nt; i++ ) {
            tt = new _WriterGtsTriangle();
            tt.setPoint0(addEdge(edges, t[3*i], t[3*i+1]));
            tt.setPoint1(addEdge(edges, t[3*i+1], t[3*i+2]));
            tt.setPoint2(addEdge(edges, t[3*i+2], t[3*i]));
            triangles.add(tt);
        }

        //- Write GTS header ----------------------------------------------
        writeAsciiLine(inOutputStream, "" + nv + " " + edges.size() + " " + triangles.size() + " GtsSurface GtsFace GtsEdge GtsVertex");

        //- Write vertices ------------------------------------------------
        double v[] = meshRef.getVertexPositions();
        for ( i = 0; i < nv; i++ ) {
            writeAsciiLine(inOutputStream, "" + v[3*i] + " " +
                v[3*i+1] + " " + v[3*i+2]);
        }

        //- Write edges ---------------------------------------------------
        for ( i = 0; i < edges.size(); i++ ) {
            e = edges.get(i);
            writeAsciiLine(inOutputStream, "" + (e.getFrom()+1) + " " + (e.getTo()+1));
        }

        //- Write triangles -----------------------------------------------
        for ( i = 0; i < triangles.size(); i++ ) {
            tt = triangles.get(i);
            writeAsciiLine(inOutputStream, "" + (tt.getPoint0()+1) + " " + (tt.getPoint1()+1) + " " + (tt.getPoint2()+1));
        }

        return offset + nv;
    }

    /// BORROW: `inSceneRef`: valid during the call.
    public static void
    exportEnvironment(OutputStream inOutputStream, SimpleScene inSceneRef)
        throws Exception
    {
        //-----------------------------------------------------------------
        ArrayList<SimpleBody> objs;
        /// BORROW: geometry of an element of `objs`; valid in this method.
        Geometry gRef;
        /// BORROW: `gRef` or its internal mesh; null for other geometries; valid in this method.
        TriangleMesh meshRef;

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

            //-----------------------------------------------------------------
            if ( meshRef != null ) {
                baseVertexStart += exportMesh(inOutputStream, meshRef, baseVertexStart);
            }
        }
    }
}
