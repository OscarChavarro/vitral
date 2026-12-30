package vsdk.toolkit.environment.geometry.surface;
import java.io.Serial;

// Java basic classes

// VitralSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;

public class TriangleStripMesh extends Surface {

//= Class attributes ========================================================

    @Serial private static final long serialVersionUID = 20060807L;

    // Basic mesh data model
    private String name = "default";
    private Vertex[] vertexes;
    private int[][] strips;

//= Basic class management methods ==========================================

    public TriangleStripMesh() {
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

        for ( i = 0; i < vertexes.length; i++ ) {
            double x = vertexes[i].getPosition().x();
            double y = vertexes[i].getPosition().y();
            double z = vertexes[i].getPosition().z();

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

    @Override
    public void getBounds(GeometryBounds result)
    {
        double minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
        boolean first = true;
        for ( int i = 0; vertexes != null && strips != null && i < strips.length; i++ ) {
            final int[] strip = strips[i];
            for ( int j = 0; strip != null && strip.length > 2 && j < strip.length; j++ ) {
                final int index = strip[j];
                // The indexes out of range are skipped, as in the intersections
                if ( index < 0 || index >= vertexes.length ) {
                    continue;
                }
                final Vector3Dd p = vertexes[index].getPosition();
                final double x = p.x();
                final double y = p.y();
                final double z = p.z();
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

    public Vertex[] getVertexes() {
        return this.vertexes;
    }

    public Vertex getVertexAt(int index) {
        return this.vertexes[index];
    }

    public void setVertexes(Vertex[] vertexes) {
        this.vertexes = vertexes;
    }

    public void setStrips(int indexes[][])
    {
        this.strips = indexes;
    }

    public int[][] getStrips()
    {
        return strips;
    }

    /**
    The triangles of the strips, as a triangle mesh sharing the vertex
    positions: in each strip, every vertex after the first two closes a
    triangle with the two before it, alternating their order so all the
    triangles keep the orientation of the first one. Triangles with a
    repeated vertex (used to join strips) are skipped.
    @return a new mesh with positions and triangles only, or null if there
    are no vertexes or strips
    */
    /// OWN (return): new object; the caller holds it.
    public TriangleMesh exportToTriangleMesh()
    {
        if ( vertexes == null || strips == null ) {
            return null;
        }
        /// OWN: returned to the caller.
        TriangleMesh mesh = new TriangleMesh();
        double[] positions;
        int[] indexes;
        int count = 0;
        int i;
        int j;

        for ( i = 0; i < strips.length; i++ ) {
            if ( strips[i] != null && strips[i].length > 2 ) {
                count += strips[i].length - 2;
            }
        }
        mesh.initVertexPositionsArray(vertexes.length);
        positions = mesh.getVertexPositions();
        for ( i = 0; i < vertexes.length; i++ ) {
            positions[3*i] = vertexes[i].getPosition().x();
            positions[3*i+1] = vertexes[i].getPosition().y();
            positions[3*i+2] = vertexes[i].getPosition().z();
        }
        int[] all = new int[3*count];
        count = 0;
        for ( i = 0; i < strips.length; i++ ) {
            int[] strip = strips[i];
            for ( j = 2; strip != null && j < strip.length; j++ ) {
                int p0 = (j % 2 == 0) ? strip[j-2] : strip[j-1];
                int p1 = (j % 2 == 0) ? strip[j-1] : strip[j-2];
                int p2 = strip[j];
                if ( p0 == p1 || p1 == p2 || p0 == p2 ) {
                    continue;
                }
                all[3*count] = p0;
                all[3*count+1] = p1;
                all[3*count+2] = p2;
                count++;
            }
        }
        mesh.initTriangleArrays(count);
        indexes = mesh.getTriangleIndexes();
        System.arraycopy(all, 0, indexes, 0, 3*count);
        return mesh;
    }

    /**
    @param t its first element receives the distance of the hit
    @return true if the ray hits the triangle after its origin
    */
    private static boolean intersectTriangle(Ray ray, Vector3Dd v0, Vector3Dd v1, Vector3Dd v2, double[] t)
    {
        Vector3Dd e1 = v1.subtract(v0);
        Vector3Dd e2 = v2.subtract(v0);
        Vector3Dd h = ray.getDirection().crossProduct(e2);
        double a = e1.dotProduct(h);
        if ( Math.abs(a) < VSDK.EPSILON ) {
            return false;
        }
        double f = 1.0 / a;
        Vector3Dd s = ray.getOrigin().subtract(v0);
        double u = f * s.dotProduct(h);
        if ( u < 0.0 || u > 1.0 ) {
            return false;
        }
        Vector3Dd q = s.crossProduct(e1);
        double v = f * ray.getDirection().dotProduct(q);
        if ( v < 0.0 || u + v > 1.0 ) {
            return false;
        }
        double tt = f * e2.dotProduct(q);
        if ( tt > VSDK.EPSILON ) {
            t[0] = tt;
            return true;
        }
        return false;
    }

    /**
    The triangle that a ray hits nearest to a distance.
    @param nearT the distance: 0 to look for the first hit
    @param outT its first element receives the distance of the hit
    @param outNormal its first element receives the unit normal of the
    triangle, on the side of the triangles of exportToTriangleMesh
    @return true if the ray hits any triangle
    */
    private boolean findTriangle(Ray ray, double nearT, double[] outT, Vector3Dd[] outNormal)
    {
        if ( vertexes == null || strips == null ) {
            return false;
        }
        boolean found = false;
        double best = 1e308;
        double[] t = {0};

        for ( int[] strip : strips ) {
            for ( int i = 2; strip != null && i < strip.length; i++ ) {
                // The order of exportToTriangleMesh, which gives the outer side
                boolean isEven = i % 2 == 0;
                int i0 = isEven ? strip[i-2] : strip[i-1];
                int i1 = isEven ? strip[i-1] : strip[i-2];
                int i2 = strip[i];
                if ( i0 < 0 || i1 < 0 || i2 < 0 ||
                     i0 >= vertexes.length || i1 >= vertexes.length || i2 >= vertexes.length ) {
                    continue;
                }

                Vector3Dd v0 = vertexes[i0].getPosition();
                Vector3Dd v1 = vertexes[i1].getPosition();
                Vector3Dd v2 = vertexes[i2].getPosition();
                if ( intersectTriangle(ray, v0, v1, v2, t) && Math.abs(t[0] - nearT) < best ) {
                    best = Math.abs(t[0] - nearT);
                    outT[0] = t[0];
                    outNormal[0] = v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized();
                    found = true;
                }
            }
        }
        return found;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    @param inOut_Ray
    @return the ray with the distance of the hit, or null if there is none
    */
    /// OWN (return): new object; the caller holds it.
    public Ray
    doIntersectionFirstHit(Ray inOut_Ray) {
        RayHit hit = new RayHit();
        if ( doIntersectionFirstHit(inOut_Ray, hit) ) {
            return hit.getRay();
        }
        return null;
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        double[] bestT = {0};
        Vector3Dd[] bestN = {null};

        if ( !findTriangle(inRay, 0, bestT, bestN) ) {
            return false;
        }
        if ( outHitRef != null ) {
            if ( outHitRef.shouldStoreRay() || outHitRef.needsAnySurfaceData() ) {
                outHitRef.setRay(inRay.withT(bestT[0]));
            }
            else {
                outHitRef.setHitDistance(bestT[0]);
            }
            if ( outHitRef.needsPoint() ) {
                outHitRef.setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(bestT[0])));
            }
            if ( outHitRef.needsNormal() ) {
                outHitRef.setNormal(bestN[0]);
            }
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inRay
    @param inT
    @param outDataRef
    */
    /// BORROW: `outDataRef`: valid during the call.
    public void
    doExtraInformation(Ray inRay, double inT,
                                   RayHit outDataRef) {
        if ( outDataRef == null ) {
            return;
        }
        outDataRef.setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(inT)));
        double[] t = {0};
        Vector3Dd[] normal = {null};
        if ( outDataRef.needsNormal() && findTriangle(inRay, inT, t, normal) ) {
            outDataRef.setNormal(normal[0]);
        }
    }
}
