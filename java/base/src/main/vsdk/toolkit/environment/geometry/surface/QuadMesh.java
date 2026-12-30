package vsdk.toolkit.environment.geometry.surface;
import java.io.Serial;

// Java basic classes
import java.util.ArrayList;

// VitralSDK classes
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;

/**
This class represents a "basic" quad mesh. Its model is based in a set
of vertexes and triangles (the edges are not store explicitly, and there
can not be an edge not forming part of a quad).

As every model class or `Entity` in VSDK, this class only can represent
(store in memory) the mesh model. It doesn't provide persistence or rendering
functionality, as this could be found at `io` and `render` packages.
Nevertheles, this class will be highly coupled with both of those, so
making any change here will impact highly that code.

This class does not ensure nor impose data integrity, and this will be the 
sole responsability of the cooperating utilities and applications.

\todo  Document more this class (include samples and data structure diagrams)
*/
public class QuadMesh extends Surface {

//= Class attributes ========================================================

    @Serial private static final long serialVersionUID = 20080512L;

    // Basic mesh data model
    private String name = "default";

    // Consecutive triads of x/y/z point coordinates
    private double[] vertexPositions;

    // Consecutive triads of nx/ny/nz vertex normal coordinates
    private double[] vertexNormals;

    // Consecutive triads of nx/ny/nz vertex binormal coordinates (can be null)
    private double[] vertexBinormals;

    // Consecutive triads of nx/ny/nz vertex tangent coordinates (can be null)
    private double[] vertexTangents;

    // Consecutive triads of r/g/b vertex color components (can be null)
    private double[] vertexColors;

    // Consecutive pairs of u/v vertex texture coordinates (can be null)
    private double[] vertexUvs;

    private ArrayList<ArrayList<Integer>> incidentQuadsPerVertexArray;

    /// Consecutive quads of p0/p1/p2/p3 indices into the vertex arrays
    private int[] quadIndices;

    // Auxiliary components for data model
    //private SimpleMaterial[] materials;
    //private Image[] textures;

    // Auxiliary data structures for storage of parcial results and 
    // preprocessing

//= Basic class management methods ==========================================

    public QuadMesh() {
        vertexPositions = null;
        vertexNormals = null;
        vertexBinormals = null;
        vertexTangents = null;
        vertexColors = null;
        vertexUvs = null;
        quadIndices = null;
        incidentQuadsPerVertexArray = null;
    }

    public String getName() {
        return this.name;
    }

    public void getVertexAt(int i, Vertex vertex) {
        vertex.setPosition(vertex.getPosition().withX(vertexPositions[3*i]));
        vertex.setPosition(vertex.getPosition().withY(vertexPositions[3*i+1]));
        vertex.setPosition(vertex.getPosition().withZ(vertexPositions[3*i+2]));
        if ( vertexNormals != null ) {
            vertex.setUnnormalizedNormal(vertex.getNormal().withX(vertexNormals[3*i]));
            vertex.setUnnormalizedNormal(vertex.getNormal().withY(vertexNormals[3*i+1]));
            vertex.setUnnormalizedNormal(vertex.getNormal().withZ(vertexNormals[3*i+2]));
        }
        if ( vertexBinormals != null ) {
            vertex.setBinormal(vertex.getBinormal().withX(vertexBinormals[3*i]));
            vertex.setBinormal(vertex.getBinormal().withY(vertexBinormals[3*i+1]));
            vertex.setBinormal(vertex.getBinormal().withZ(vertexBinormals[3*i+2]));
        }
        if ( vertexTangents != null ) {
            vertex.setTangent(vertex.getTangent().withX(vertexTangents[3*i]));
            vertex.setTangent(vertex.getTangent().withY(vertexTangents[3*i+1]));
            vertex.setTangent(vertex.getTangent().withZ(vertexTangents[3*i+2]));
        }
        if ( vertexUvs != null ) {
            vertex.setU(vertexUvs[2*i]);
            vertex.setV(vertexUvs[2*i+1]);
        }
    }

    public void setName(String name) {
        this.name = name;
    }

    public void initVertexPositionsArray(int n)
    {
        vertexPositions = new double[n*3];
        //vertexNormals = new double[n*3];
        //vertexBinormals = new double[n*3];
        //vertexTangents = new double[n*3];
        //vertexUvs = new double[n*2];
        //vertexColors = null;
        incidentQuadsPerVertexArray = new ArrayList<ArrayList<Integer>>();
    }

    public void initVertexColorsArray()
    {
        int n = getNumVertices();
        vertexColors = new double[n*3];
    }

    public void initVertexNormalsArray()
    {
        int n = getNumVertices();
        vertexNormals = new double[n*3];
    }

    /**
    Texture coordinates, two per vertex.
    C++ port note: the C++ QuadMesh gives its list of coordinates, which its
    callers fill
    */
    public void initVertexUvsArray()
    {
        int n = getNumVertices();
        vertexUvs = new double[n*2];
    }

    /**
    This method provides a clear structured form of defining the mesh vertexes,
    but it is inefficient. Its use is discouraged for applications manipulating
    big meshes.
    @param vertexes
    */
    public void setVertexes(Vertex[] vertexes) {
        int n, i;

        n = vertexes.length;

        initVertexPositionsArray(n);
        initVertexNormalsArray();
        //initVertexBinormalsArray();
        //initVertexTangentsArray();

        for ( i = 0; i < n; i++ ) {
            vertexPositions[3*i] = vertexes[i].getPosition().x();
            vertexPositions[3*i+1] = vertexes[i].getPosition().y();
            vertexPositions[3*i+2] = vertexes[i].getPosition().z();
            vertexNormals[3*i] = vertexes[i].getNormal().x();
            vertexNormals[3*i+1] = vertexes[i].getNormal().y();
            vertexNormals[3*i+2] = vertexes[i].getNormal().z();
            //vertexBinormals[3*i] = vertexes[i].binormal.x();
            //vertexBinormals[3*i+1] = vertexes[i].binormal.y();
            //vertexBinormals[3*i+2] = vertexes[i].binormal.z();
            //vertexTangents[3*i] = vertexes[i].tangent.x();
            //vertexTangents[3*i+1] = vertexes[i].tangent.y();
            //vertexTangents[3*i+2] = vertexes[i].tangent.z();
            //vertexUvs[2*i] = vertexes[i].u;
            //vertexUvs[2*i+1] = vertexes[i].v;
        }
    }

    public void initQuadArrays(int n)
    {
        quadIndices = new int[n*4];
    }

    /**
    Given a vertex structure and an `i` position, this method copies
    the information from the structure in to the i-th vertex arrays position.
    PRE: 0 <= i < vertexPositions.length/3
    @param i
    @param vertex
    */
    public void setVertexAt(int i, Vertex vertex) {
        vertexPositions[3*i] = vertex.getPosition().x();
        vertexPositions[3*i+1] = vertex.getPosition().y();
        vertexPositions[3*i+2] = vertex.getPosition().z();
        if ( vertexNormals != null ) {
            vertexNormals[3*i] = vertex.getNormal().x();
            vertexNormals[3*i+1] = vertex.getNormal().y();
            vertexNormals[3*i+2] = vertex.getNormal().z();
        }
        if ( vertexBinormals != null ) {
            vertexBinormals[3*i] = vertex.getBinormal().x();
            vertexBinormals[3*i+1] = vertex.getBinormal().y();
            vertexBinormals[3*i+2] = vertex.getBinormal().z();
        }
        if ( vertexTangents != null ) {
            vertexTangents[3*i] = vertex.getTangent().x();
            vertexTangents[3*i+1] = vertex.getTangent().y();
            vertexTangents[3*i+2] = vertex.getTangent().z();
        }
        if ( vertexUvs != null ) {
            vertexUvs[2*i] = vertex.getU();
            vertexUvs[2*i+1] = vertex.getV();
        }
    }

    /**
    Given a triangle structure and an `i` position, this method copies
    the information from the structure in to the i-th triangle arrays position.
    PRE: 0 <= i < vertexPositions.length/3
    @param i
    @param p0
    @param p1
    @param p2
    @param p3
    */
    public void setQuadAt(int i, int p0, int p1, int p2, int p3) {
        quadIndices[4*i] = p0;
        quadIndices[4*i+1] = p1;
        quadIndices[4*i+2] = p2;
        quadIndices[4*i+3] = p3;
    }

    public int getNumVertices()
    {
        if ( vertexPositions == null ) return 0;
        return vertexPositions.length/3;
    }

    public int getNumQuads()
    {
        if ( quadIndices == null ) return 0;
        return quadIndices.length/4;
    }

    public double[] getVertexPositions()
    {
        return vertexPositions;
    }

    public double[] getVertexNormals()
    {
        return vertexNormals;
    }

    public double[] getVertexBinormals()
    {
        return vertexBinormals;
    }

    public double[] getVertexTangents()
    {
        return vertexTangents;
    }

    public double[] getVertexColors()
    {
        return vertexColors;
    }

    public double[] getVertexUvs()
    {
        return vertexUvs;
    }

    public int[] getQuadIndices()
    {
        return quadIndices;
    }

//= Fundamental geometry operations methods =================================

    /**
    Calculates the vertex normals: the average of the normals of the quads
    incident on each vertex. Quads with "incorrect" indexes are skipped.
    */
    public void calculateNormals() {
        int i;
        int k;
        int n = getNumVertices();

        initVertexNormalsArray();
        for ( i = 0; i < getNumQuads(); i++ ) {
            Vector3Dd[] p = new Vector3Dd[4];
            boolean valid = true;

            for ( k = 0; k < 4; k++ ) {
                int j = quadIndices[4*i+k];
                if ( j < 0 || j >= n ) {
                    valid = false;
                    break;
                }
                p[k] = new Vector3Dd(vertexPositions[3*j],
                    vertexPositions[3*j+1], vertexPositions[3*j+2]);
            }
            if ( !valid ) {
                continue;
            }

            Vector3Dd n1 = p[1].subtract(p[0]).crossProduct(p[2].subtract(p[0])).normalized();
            Vector3Dd n2 = p[2].subtract(p[0]).crossProduct(p[3].subtract(p[0])).normalized();
            Vector3Dd normal = n1.add(n2).normalized();

            for ( k = 0; k < 4; k++ ) {
                int j = quadIndices[4*i+k];
                vertexNormals[3*j] += normal.x();
                vertexNormals[3*j+1] += normal.y();
                vertexNormals[3*j+2] += normal.z();
            }
        }
        for ( i = 0; i < n; i++ ) {
            Vector3Dd normal = new Vector3Dd(vertexNormals[3*i],
                vertexNormals[3*i+1], vertexNormals[3*i+2]).normalized();
            vertexNormals[3*i] = normal.x();
            vertexNormals[3*i+1] = normal.y();
            vertexNormals[3*i+2] = normal.z();
        }
    }

    /** Needed for supplying the Geometry.getMinMax operation */
    /// OWN (return): new object; the caller holds it.
    private double[] calculateMinMaxPositions() {
        /// OWN: returned to the caller.
        double[] minMax = new double[6];

        double minX = Double.MAX_VALUE;
        double minY = Double.MAX_VALUE;
        double minZ = Double.MAX_VALUE;
        double maxX = -Double.MAX_VALUE;
        double maxY = -Double.MAX_VALUE;
        double maxZ = -Double.MAX_VALUE;
        int i;

        for ( i = 0; i < getNumVertices(); i++ ) {
            double x = vertexPositions[3*i+0];
            double y = vertexPositions[3*i+1];
            double z = vertexPositions[3*i+2];

            if ( x < minX ) minX = x;
            if ( y < minY ) minY = y;
            if ( z < minZ ) minZ = z;
            if ( x > maxX ) maxX = x;
            if ( y > maxY ) maxY = y;
            if ( z > maxZ ) maxZ = z;
        }
        minMax[0] = minX;
        minMax[1] = minY;
        minMax[2] = minZ;
        minMax[3] = maxX;
        minMax[4] = maxY;
        minMax[5] = maxZ;
        return minMax;
    }

    /**
    Provides an object to text report convertion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    @return a human readable representation of current QuadMesh information
    */
    @Override
    public String toString() {
        String msg;
        int i;
        /// OWN: used only in this method; released at its end.
        double mm[];

        mm = getMinMax();
        Vector3Dd p;

        msg = "- QuadMesh ------------------------------------------------------------\n";
        msg += "  - Number of quads:" + getNumQuads() + "\n";
        msg += "  - Number of vertexes:" + getNumVertices() + "\n";
        p = new Vector3Dd(mm[0], mm[1], mm[2]);
        msg += "  - MINMAX: " + p;
        p = new Vector3Dd(mm[3], mm[4], mm[5]);
        msg += " - " + p + "\n";
        msg += "---------------------------------------------------------------------------\n";
        return msg;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    @param inOut_Ray
    @return true if given ray intersects current QuadMesh
    */
    /// OWN (return): new object; the caller holds it.
    public Ray
    doIntersectionFirstHit(Ray inOut_Ray) {
        /// OWN: used only in this method; released at its end.
        RayHit hit = new RayHit(RayHit.DETAIL_NONE, true);
        if ( doIntersectionFirstHit(inOut_Ray, hit) ) {
            return hit.getRay();
        }
        return null;
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        return exportToTriangleMeshGroup().doIntersectionFirstHit(inRay, outHitRef);
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inT
    */
    /// BORROW: `outDataRef`: valid during the call.
    public void
    doExtraInformation(Ray inRay, double inT,
                                   RayHit outDataRef) {
        if ( outDataRef == null ) {
            return;
        }
        exportToTriangleMeshGroup().doExtraInformation(inRay, inT, outDataRef);
    }

    /**
    @return INSIDE, OUTSIDE or LIMIT constant value
    */
    @Override
    public int doContainmentTest(Vector3Dd p, double distanceTolerance)
    {
        return exportToTriangleMeshGroup().doContainmentTest(p, distanceTolerance);
    }

    @Override
    public void getBounds(GeometryBounds result)
    {
        double minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
        boolean first = true;
        for ( int i = 0; quadIndices != null && i < quadIndices.length; i++ ) {
            final int index = quadIndices[i];
            if ( index < 0 || index >= getNumVertices() ) {
                result.setIndeterminate();
                return;
            }
            final double x = vertexPositions[3*index];
            final double y = vertexPositions[3*index+1];
            final double z = vertexPositions[3*index+2];
            if ( !Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z) ) {
                result.setIndeterminate();
                return;
            }
            if ( first ) {
                minX = maxX = x;
                minY = maxY = y;
                minZ = maxZ = z;
                first = false;
            }
            minX = Math.min(minX, x);
            minY = Math.min(minY, y);
            minZ = Math.min(minZ, z);
            maxX = Math.max(maxX, x);
            maxY = Math.max(maxY, y);
            maxZ = Math.max(maxZ, z);
        }
        if ( first ) {
            result.setEmpty();
        }
        else {
            result.setFinite(new Vector3Dd(minX, minY, minZ), new Vector3Dd(maxX, maxY, maxZ));
        }
    }

    /**
    Check the general interface contract in superclass method
    Geometry.getMinMax.
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller holds it.
    @Override
    public double[] getMinMax() {
        return calculateMinMaxPositions();
    }

    // Todo!
    /// OWN (return): new object; the caller holds it.
    public TriangleMeshGroup exportToTriangleMeshGroup()
    {
        /// OWN: returned to the caller.
        TriangleMeshGroup group = new TriangleMeshGroup();

        int nVertices = getNumVertices();
        int nQuads = getNumQuads();
        if ( nVertices <= 0 || nQuads <= 0 ) {
            return group;
        }

        Vertex[] vertices = new Vertex[nVertices];
        for ( int i = 0; i < nVertices; i++ ) {
            Vector3Dd p = new Vector3Dd(
                vertexPositions[3*i],
                vertexPositions[3*i+1],
                vertexPositions[3*i+2]);
            if ( vertexNormals != null ) {
                Vector3Dd n = new Vector3Dd(
                    vertexNormals[3*i],
                    vertexNormals[3*i+1],
                    vertexNormals[3*i+2]);
                vertices[i] = new Vertex(p, n);
            }
            else {
                vertices[i] = new Vertex(p);
            }
        }

        Triangle[] triangles = new Triangle[nQuads*2];
        for ( int i = 0; i < nQuads; i++ ) {
            int p0 = quadIndices[4*i];
            int p1 = quadIndices[4*i+1];
            int p2 = quadIndices[4*i+2];
            int p3 = quadIndices[4*i+3];
            triangles[2*i] = new Triangle(p0, p1, p2);
            triangles[2*i+1] = new Triangle(p0, p2, p3);
        }

        TriangleMesh mesh = new TriangleMesh();
        mesh.setVertexes(vertices, vertexNormals != null, false, false, false);
        mesh.setTriangles(triangles);
        mesh.calculateNormals();

        mesh.setName(name + "_triangulated");
        group.addMesh(mesh);
        return group;
    }
}
