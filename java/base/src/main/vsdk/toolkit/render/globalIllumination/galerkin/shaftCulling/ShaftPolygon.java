package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;

/**
A convex polygon of at most MAXIMUM_VERTICES vertices (a triangle or a
quadrilateral) in its plane, with the bounds of its vertices: one end of a
polygon-to-polygon shaft (Shaft.constructFromPolygonToPolygon).

Value: built empty, then set once by its maker (GalerkinElement.initPolygon).
*/
public final class ShaftPolygon {
    private static final int MAXIMUM_VERTICES = 4;

    private Vector3Dd normal;
    private double planeConstant;
    private AxisAlignedBoundingBox bounds;
    private final Vector3Dd[] vertex;
    private int numberOfVertices;

    /** A polygon without vertices, with empty bounds */
    public ShaftPolygon() {
        normal = new Vector3Dd();
        planeConstant = 0.0;
        bounds = AxisAlignedBoundingBox.empty();
        vertex = new Vector3Dd[MAXIMUM_VERTICES];
        for ( int i = 0; i < MAXIMUM_VERTICES; i++ ) {
            vertex[i] = new Vector3Dd();
        }
        numberOfVertices = 0;
    }

    public static int getMaximumVertices() {
        return MAXIMUM_VERTICES;
    }

    public Vector3Dd getNormal() {
        return normal;
    }

    public double getPlaneConstant() {
        return planeConstant;
    }

    public AxisAlignedBoundingBox getBounds() {
        return bounds;
    }

    public int getNumberOfVertices() {
        return numberOfVertices;
    }

    public Vector3Dd getVertex(int index) {
        return vertex[index];
    }

    /** The plane of the polygon: normal . x + planeConstant = 0 */
    public void setPlane(Vector3Dd inNormal, double inPlaneConstant) {
        normal = inNormal;
        planeConstant = inPlaneConstant;
    }

    /**
    The vertices of the polygon, in order (at most MAXIMUM_VERTICES); the
    bounds become the empty box expanded by each of them, in that order
    */
    /// BORROW: `inVerticesRef`: valid during the call.
    public void setVertices(Vector3Dd[] inVerticesRef, int inNumberOfVertices) {
        if ( inNumberOfVertices < 0 || inNumberOfVertices > MAXIMUM_VERTICES ) {
            Logger.reportMessage("ShaftPolygon", Logger.FATAL_ERROR, "setVertices", "Too many vertices for a shaft polygon");
        }
        numberOfVertices = inNumberOfVertices;
        bounds = AxisAlignedBoundingBox.empty();
        for ( int i = 0; i < numberOfVertices; i++ ) {
            vertex[i] = inVerticesRef[i];
            bounds = bounds.expandedBy(vertex[i]);
        }
    }
}
