package vsdk.toolkit.environment.geometry.element;

import java.io.Serial;

import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.mathCore.statistics.RaytraceStatistics;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
RayHit describes the result of a ray/geometry intersection. It is a geometric
record: of the material it only knows an opaque index, that each integrator
resolves in its own table.
*/
public class RayHit extends FundamentalEntity {
    @Serial
    private static final long serialVersionUID = 20260420L;

    public static final int DETAIL_NONE = SurfaceDetail.NONE;
    public static final int DETAIL_POINT = SurfaceDetail.POINT;
    public static final int DETAIL_NORMAL = SurfaceDetail.NORMAL;
    public static final int DETAIL_UV = SurfaceDetail.UV;
    public static final int DETAIL_TANGENT = SurfaceDetail.TANGENT;
    public static final int DETAIL_ALL =
        SurfaceDetail.ALL;

    private static final Vector3Dd ZERO_VECTOR = new Vector3Dd();

    private Vector3Dd point; // Intersection point coordinates
    private Vector3Dd normal; // Surface normal at intersection point
    private Vector3Dd tangent; // Surface tangent at intersection point
    // Note that surface binormal at intersection point must be calculated
    // by the application as the cross product (n x t).

    private double u; // Texture coordinate of intersection point
    private double v;

    // The intersection point in the coordinates of the geometry of the hit
    // body, before its placement, where solid textures are evaluated. Bodies
    // fill it together with `point`.
    private Vector3Dd objectPoint;

    // This can be null for miss results.
    private Ray ray; // Intersected ray with valid t at hit point

    private int requiredDetailMask;
    private int availableDetailMask;
    private boolean detailAvailabilityKnown;
    private boolean storeRay;
    private double hitDistance;
    private boolean hitDistanceKnown;
    // Identity of the hit primitive, -1 when unknown or not applicable: the
    // mesh of a TriangleMeshGroup and the triangle of that mesh (or of a
    // TriangleMesh). It belongs to the query, not to the geometry, so
    // threads sharing one geometry do not overwrite each other's result.
    private int meshIndex;
    private int triangleIndex;
    // Index of the hit primitive in the prepared scene, -1 when unknown
    private int instanceIndex;
    // Opaque material of the hit, -1 when unknown. Each level gives it in its
    // own numbering: a mesh, the index in its materials; a body, the index of
    // `SimpleBody.getAppearance`; a prepared scene, the one of its table.
    private int materialIndex;

    public RayHit()
    {
        this(DETAIL_ALL, true);
    }

    public RayHit(int requiredDetailMask)
    {
        this(requiredDetailMask, true);
    }

    public RayHit(int requiredDetailMask, boolean storeRay)
    {
        this.requiredDetailMask = requiredDetailMask;
        this.storeRay = storeRay;
        clear();
        RaytraceStatistics.recordRayHitInstance();
    }

    public RayHit(RayHit other)
    {
        this(other.requiredDetailMask);
        clone(other);
    }

    public final void clear()
    {
        point = ZERO_VECTOR;
        normal = ZERO_VECTOR;
        tangent = ZERO_VECTOR;
        u = 0;
        v = 0;
        objectPoint = ZERO_VECTOR;
        ray = null;
        availableDetailMask = DETAIL_NONE;
        detailAvailabilityKnown = false;
        hitDistance = 0;
        hitDistanceKnown = false;
        meshIndex = -1;
        triangleIndex = -1;
        instanceIndex = -1;
        materialIndex = -1;
    }

    public final void reset(int newRequiredDetailMask)
    {
        requiredDetailMask = newRequiredDetailMask;
        clear();
    }

    public void resetForDistanceOnly()
    {
        requiredDetailMask = DETAIL_NONE;
        ray = null;
        availableDetailMask = DETAIL_NONE;
        detailAvailabilityKnown = false;
        hitDistance = 0;
        hitDistanceKnown = false;
        meshIndex = -1;
        triangleIndex = -1;
        instanceIndex = -1;
        materialIndex = -1;
    }

    public final void clone(RayHit other)
    {
        RaytraceStatistics.recordHitInfoClone();
        this.requiredDetailMask = other.requiredDetailMask;
        this.storeRay = other.storeRay;
        this.availableDetailMask = other.availableDetailMask;
        this.detailAvailabilityKnown = other.detailAvailabilityKnown;
        this.hitDistance = other.hitDistance;
        this.hitDistanceKnown = other.hitDistanceKnown;
        this.meshIndex = other.meshIndex;
        this.triangleIndex = other.triangleIndex;
        this.instanceIndex = other.instanceIndex;
        this.materialIndex = other.materialIndex;
        this.point = other.point;
        this.normal = other.normal;
        this.tangent = other.tangent;
        this.u = other.u;
        this.v = other.v;
        this.objectPoint = other.objectPoint;
        this.ray = other.ray;
    }

    // Legacy producers may leave availability unknown; requested is not available.
    public boolean isDetailAvailabilityKnown() { return detailAvailabilityKnown; }
    public int getAvailableDetailMask() { return availableDetailMask; }
    public void beginDetailEvaluation() { availableDetailMask = DETAIL_NONE; detailAvailabilityKnown = true; }
    public void markDetailAvailable(int mask) { availableDetailMask |= mask & DETAIL_ALL; }

    public int getRequiredDetailMask()
    {
        return requiredDetailMask;
    }

    public void setRequiredDetailMask(int requiredDetailMask)
    {
        this.requiredDetailMask = requiredDetailMask;
    }

    public boolean shouldStoreRay()
    {
        return storeRay;
    }

    public void setStoreRay(boolean storeRay)
    {
        this.storeRay = storeRay;
    }

    public boolean needsPoint()
    {
        return (requiredDetailMask & DETAIL_POINT) != 0;
    }

    public boolean needsNormal()
    {
        return (requiredDetailMask & DETAIL_NORMAL) != 0;
    }

    public boolean needsTextureCoordinates()
    {
        return (requiredDetailMask & DETAIL_UV) != 0;
    }

    public boolean needsTangent()
    {
        return (requiredDetailMask & DETAIL_TANGENT) != 0;
    }

    public boolean needsAnySurfaceData()
    {
        return requiredDetailMask != DETAIL_NONE;
    }

    /// BORROW (return): attribute `ray`.
    public Ray getRay()
    {
        return ray;
    }

    public void setRay(Ray ray)
    {
        this.ray = ray;
        if ( ray != null ) {
            hitDistance = ray.getT();
            hitDistanceKnown = true;
        }
    }

    public boolean hasHitDistance()
    {
        return hitDistanceKnown;
    }

    public double getHitDistance()
    {
        if ( hitDistanceKnown ) {
            return hitDistance;
        }
        if ( ray != null ) {
            return ray.getT();
        }
        return 0;
    }

    public void setHitDistance(double hitDistance)
    {
        this.hitDistance = hitDistance;
        this.hitDistanceKnown = true;
    }

    public int getMeshIndex()
    {
        return meshIndex;
    }

    public void setMeshIndex(int meshIndex)
    {
        this.meshIndex = meshIndex;
    }

    public int getTriangleIndex()
    {
        return triangleIndex;
    }

    public void setTriangleIndex(int triangleIndex)
    {
        this.triangleIndex = triangleIndex;
    }

    public int getInstanceIndex()
    {
        return instanceIndex;
    }

    public void setInstanceIndex(int instanceIndex)
    {
        this.instanceIndex = instanceIndex;
    }

    public int getMaterialIndex()
    {
        return materialIndex;
    }

    public void setMaterialIndex(int materialIndex)
    {
        this.materialIndex = materialIndex;
    }

    /**
    @return true if the ray arrives on the side the normal points to; it needs
    the ray and the normal
    */
    public boolean isFrontFacing()
    {
        return ray != null && ray.getDirection().dotProduct(normal) < 0;
    }

    public Vector3Dd getPoint()
    {
        return point;
    }

    public void setPoint(Vector3Dd value)
    {
        point = value;
    }

    public Vector3Dd getNormal()
    {
        return normal;
    }

    public void setNormal(Vector3Dd value)
    {
        normal = value;
    }

    public Vector3Dd getTangent()
    {
        return tangent;
    }

    public void setTangent(Vector3Dd value)
    {
        tangent = value;
    }

    public double getU()
    {
        return u;
    }

    public void setU(double value)
    {
        u = value;
    }

    public double getV()
    {
        return v;
    }

    public void setV(double value)
    {
        v = value;
    }

    public Vector3Dd getObjectPoint()
    {
        return objectPoint;
    }

    public void setObjectPoint(Vector3Dd value)
    {
        objectPoint = value;
    }
}
