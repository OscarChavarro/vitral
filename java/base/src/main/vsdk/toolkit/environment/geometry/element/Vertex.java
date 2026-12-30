package vsdk.toolkit.environment.geometry.element;
import java.io.Serial;

import java.util.ArrayList;
import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A vertex is a basic data pack for tipically used operations in computer
graphics, as polygon mesh representations and basic visualization algorithms
and shaders.

This class is meant as a modeling facility for polygon meshes, and a common
structure for operation signatures.

Note that this is merely a data structure: its attributes are reached with
their get and set methods. `setNormal` normalizes its argument, and
`setUnnormalizedNormal` does not.  This structure is not supposed to
evolve or change in time radically.

This class is supposed to be used as basic element for building polygons in
three dimensional space. Note that is being currently used in polygon meshes
(surfaces as such TriangleMesh) and on structured solid polygons, as such
BinarySpacePartitioningTreeSolid.
*/
public class Vertex extends FundamentalEntity
{
    @Serial private static final long serialVersionUID = 20060502L;

    ///
    private Vector3Dd position;

    ///
    private Vector3Dd normal;

    ///
    private Vector3Dd binormal;

    ///
    private Vector3Dd tangent;

    /// Texture coordinates
    private double u;
    private double v;

    ///
    /// BORROW: list of the caller, may be null; copies of the vertex share it.
    private ArrayList<Triangle> incidentTrianglesRef;

    public Vertex(double x, double y, double z) {
        position = new Vector3Dd(x, y, z);
        normal = new Vector3Dd(1, 0, 0);
        binormal = new Vector3Dd(0, 1, 0);
        tangent = new Vector3Dd(0, 0, 1);
        incidentTrianglesRef = null;
        u = 0.0;
        v = 0.0;
    }

    public Vertex(Vector3Dd position) {
        this.position = position;
        normal = new Vector3Dd(1, 0, 0);
        binormal = new Vector3Dd(0, 1, 0);
        tangent = new Vector3Dd(0, 0, 1);
        incidentTrianglesRef = null;
        u = 0.0;
        v = 0.0;
    }

    public Vertex(Vector3Dd position, Vector3Dd normal) {
        this.position = new Vector3Dd(position);
        this.normal = new Vector3Dd(normal).normalized();

        binormal = new Vector3Dd(0, 1, 0);
        tangent = new Vector3Dd(0, 0, 1);
        incidentTrianglesRef = null;
        u = 0.0;
        v = 0.0;
    }

    public Vertex(Vector3Dd position, Vector3Dd normal, double u, double v) {
        this.position = new Vector3Dd(position);
        this.normal = new Vector3Dd(normal).normalized();

        binormal = new Vector3Dd(0, 1, 0);
        tangent = new Vector3Dd(0, 0, 1);
        incidentTrianglesRef = null;
        this.u = u;
        this.v = v;
    }

    public Vertex(Vector3Dd position, Vector3Dd normal, Vector3Dd binormal,
                  Vector3Dd tangent) {
        this.position = position;
        this.normal = normal;
        this.binormal = binormal;
        this.tangent = tangent;
        incidentTrianglesRef = null;
        u = 0.0;
        v = 0.0;
    }

    public Vertex(Vertex vertex) {
        position = vertex.position;
        normal = vertex.normal;
        binormal = vertex.binormal;
        tangent = vertex.tangent;
        incidentTrianglesRef=vertex.getIncidentTriangles();
        u = vertex.u;
        v = vertex.v;
    }

    public Vector3Dd getPosition() {
        return this.position;
    }

    public Vector3Dd getNormal() {
        return normal;
    }

    public Vector3Dd getBinormal() {
        return this.binormal;
    }

    public Vector3Dd getTangent() {
        return this.tangent;
    }

    public double getU() {
        return this.u;
    }

    public double getV() {
        return this.v;
    }

    /// BORROW (return): attribute `incidentTrianglesRef`.
    public ArrayList<Triangle> getIncidentTriangles() {
        return this.incidentTrianglesRef;
    }

    public void setPosition(Vector3Dd position) {
        this.position = new Vector3Dd(position);
    }

    public void setNormal(Vector3Dd normal) {
        this.normal = new Vector3Dd(normal).normalized();
    }

    /**
    Keeps `normal` as it is, without normalizing it: the meshes store their
    normals unchanged.
    @param normal
    */
    public void setUnnormalizedNormal(Vector3Dd normal) {
        this.normal = normal;
    }

    public void setBinormal(Vector3Dd binormal) {
        this.binormal = binormal;
    }

    public void setTangent(Vector3Dd tangent) {
        this.tangent = tangent;
    }

    public void setU(double u) {
        this.u = u;
    }

    public void setV(double v) {
        this.v = v;
    }

    /// BORROW: `incidentTrianglesRef`: kept in attribute `incidentTrianglesRef` (see its owner).
    public void setIncidentTriangles(ArrayList<Triangle> incidentTrianglesRef) {
        this.incidentTrianglesRef = incidentTrianglesRef;
    }

    public Triangle getIncidentTriangleAt(int index) {
        return incidentTrianglesRef.get(index);
    }

    /**
    Provides an object to text report convertion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    @return human readable representation of current vertex
    */
    @Override
    public String toString() {
        return "v " + position +" n " + normal + " UV<" +
            VSDK.formatDouble(u) + ", " + VSDK.formatDouble(v) + ">";
    }
}
