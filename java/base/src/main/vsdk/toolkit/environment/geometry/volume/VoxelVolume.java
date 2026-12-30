//= References:                                                             =
//= [KAUF1987] Kaufman, Arie. "Efficient Algorithms for 3D Scan-Conversion  =
//=     of Parametric Curves, Surfaces, and Volumes", ACM SIGGRAPH Computer =
//=     Graphics, volume 21, number 4, July 1987.                           =
//= [AMAN1987] Amanatides, John. Woo, Andrew. "A Fast Voxel Traversal      =
//=     Algorithm for Ray Tracing", Eurographics '87, 1987.                 =
//= [SNYD1987] Snyder, John. Barr, Alan. "Ray Tracing Complex Models       =
//=     Containing Surface Tessellations", SIGGRAPH '87, p. 119-128, 1987.  =

package vsdk.toolkit.environment.geometry.volume;
import java.io.Serial;

import java.util.ArrayList;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidFieldConstructions;

/**
VoxelVolume represents a voxelized paralelogram volume in memory, as the
"cubic frame buffer" proposed in [KAUF1987]. Note that this class is intended
for simpler applications in which data volume fix into main memory. Current
class doesn't support any caching or data storage optimization. When the
x/y/z sizes of the voxel volume are equal, the corresponding space covered
by the volume is the cube from the point <-1, -1, -1> to the point <1, 1, 1>.
The voxels are always assume to be square, and when dimensions are different,
the largest dimension fits in to the <-1, 1> interval (other dimensions are
proportional to maintain voxel sizes).

As current voxel volume is based in specific data samples of 8 bits per voxel,
it is not general and not well biased to processing applications. This is
just a placeholder for regions of interest in memory, as an aid to
other algorithms.

For general representation of N-dimensional images of arbitrary data sample
format, use another toolkit, like ITK or VTK.
*/
public class VoxelVolume extends Solid {
    @Serial private static final long serialVersionUID = 20070222L;

    /** Default lowest value of a voxel considered part of the solid */
    public static final int DEFAULT_THRESHOLD = 127;

    /** Smallest ray direction component not considered parallel to an axis */
    private static final double PARALLEL_EPSILON = 1.0e-12;

    /// OWN: part of this object; released with it, or in `VoxelVolume.init`.
    private ArrayList<IndexedColorImageUncompressed> data;
    private int threshold;
    // Allocates the voxels of the slices (null: the heap)
    /// BORROW: allocator of the caller or the shared `HeapArrayAllocator`; must outlive this
    /// object.
    private transient ArrayAllocator arrayAllocatorRef;

    public VoxelVolume()
    {
        data = null;
        threshold = DEFAULT_THRESHOLD;
    }

    public int getXSize()
    {
        if ( data == null || data.isEmpty() ) return 0;
        return data.get(0).getXSize();
    }

    public int getYSize()
    {
        if ( data == null || data.isEmpty() ) return 0;
        return data.get(0).getYSize();
    }

    public int getZSize()
    {
        if ( data == null || data.isEmpty() ) return 0;
        return data.size();
    }

    /**
    @return lowest value of a voxel considered part of the solid (by the ray
    intersection and by the renderers)
    */
    public int getThreshold()
    {
        return threshold;
    }

    /**
    @param threshold lowest value of a voxel considered part of the solid
    */
    public void setThreshold(int threshold)
    {
        this.threshold = threshold;
    }

    /**
    @param x voxel index along X
    @param y voxel index along Y
    @param z voxel index along Z
    @return true if the voxel is inside the volume and its value reaches the
    threshold
    */
    public boolean isFilled(int x, int y, int z)
    {
        if ( x < 0 || y < 0 || z < 0 || x >= getXSize() ||
             y >= getYSize() || z >= getZSize() ) {
            return false;
        }
        return getVoxel(x, y, z) >= threshold;
    }

    /**
    The allocator of the slices: the slices the volume holds move their
    voxels to it now, and the slices of the next `init` use it too
    */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef` (see its owner).
    public void setArrayAllocator(ArrayAllocator inArrayAllocatorRef)
    {
        arrayAllocatorRef = inArrayAllocatorRef;
        if ( data != null ) {
            for ( int i = 0; i < data.size(); i++ ) {
                data.get(i).setArrayAllocator(getArrayAllocator());
            }
        }
    }

    /** @return the allocator of the volume, `HeapArrayAllocator` by default */
    /// BORROW (return): attribute `arrayAllocatorRef`.
    public ArrayAllocator getArrayAllocator()
    {
        return arrayAllocatorRef != null ? arrayAllocatorRef : HeapArrayAllocator.getInstance();
    }

    /**
    Bytes of the volume: its slices and its fixed fields
    @return size in bytes
    */
    @Override
    public int getSizeInBytes()
    {
        int size = INT_SIZE_IN_BYTES + 2 * POINTER_SIZE_IN_BYTES;
        if ( data != null ) {
            for ( int i = 0; i < data.size(); i++ ) {
                size += POINTER_SIZE_IN_BYTES + data.get(i).getSizeInBytes();
            }
        }
        return size;
    }

    public boolean init(int xSize, int ySize, int zSize)
    {
        int z;
        ArrayList<IndexedColorImageUncompressed> localData;
        /// OWN: handed to list `localData`.
        IndexedColorImageUncompressed slice;

        localData = new ArrayList<IndexedColorImageUncompressed>();

        for ( z = 0; z < zSize; z++ ) {
            slice = new IndexedColorImageUncompressed();
            slice.setArrayAllocator(getArrayAllocator());
            if ( !slice.init(xSize, ySize) ) {
                return false;
            }
            localData.add(slice);
        }

        data = localData;
        return true;
    }

    public void putVoxel(int x, int y, int z, byte val)
    {
        try {
            if ( (x < 0 || x >= getXSize()) ||
                 (y < 0 || y >= getYSize()) ||
                 (z < 0 || z >= getZSize()) ) {
                return;
            }
            /// BORROW: element of `data`; valid in this method.
            IndexedColorImageUncompressed sliceRef = data.get(z);
            sliceRef.putPixel(x, y, val);
        }
        catch ( Exception e ) {
            //
        }
    }

    /**
    Given current voxel set geometric space (cube from <-1, -1, -1> to
    <1, 1, 1>), current voxel set size, and cell position to a voxel; this
    methods gives the position of the voxel center in world coordinates.
    @param x
    @param y
    @param z
    @return a new Vector3Dd with point position corresponding to given indexes
    inside the matrix of voxels
    */
    public Vector3Dd getVoxelPosition(int x, int y, int z)
    {
        Vector3Dd p = new Vector3Dd();
        p = p.withX(((double)x+0.5) / ((double)getXSize())*2 - 1);
        p = p.withY(((double)y+0.5) / ((double)getYSize())*2 - 1);
        p = p.withZ(((double)z+0.5) / ((double)getZSize())*2 - 1);
        return p;
    }

    /**
    Index of the voxel which contains the given coordinate of the volume cube
    (from -1 to 1) along an axis with `size` voxels. The end of the cube
    belongs to its last voxel.
    */
    private static int getContainingIndex(double coordinate, int size)
    {
        int index = (int)Math.floor((coordinate + 1) / 2 * size);
        return index == size && coordinate <= 1 ? size - 1 : index;
    }

    /**
    Partial coordinate convertion (X axis) for `x` voxel coordinate to
    corresponding voxel index.
    @param x
    @return a matrix index for the given coordinate
    */
    public int getNearestIFromX(double x)
    {
        return getContainingIndex(x, getXSize());
    }

    /**
    Partial coordinate convertion (Y axis) for `y` voxel coordinate to
    corresponding voxel index.
    @param y
    @return a matrix index for the given coordinate
    */
    public int getNearestJFromY(double y)
    {
        return getContainingIndex(y, getYSize());
    }

    /**
    Partial coordinate convertion (Z axis) for `z` voxel coordinate to
    corresponding voxel index.
    @param z
    @return a matrix index for the given coordinate
    */
    public int getNearestKFromZ(double z)
    {
        return getContainingIndex(z, getZSize());
    }

    /**
    Given current voxelset geometric space (cube from <-1, -1, -1> to
    <1, 1, 1>), current voxelset size, and cell position to a voxel; this
    methods gives the voxel value with a position corresponding to coordinate
    <x, y, z> (inside voxel space cube).
    @param x
    @param y
    @param z
    @return value of voxel at specified indexed position
    */
    public int getVoxelAtPosition(double x, double y, double z)
    {
        if ( x < -1 || x > 1 || y < -1 || y > 1 || z < -1 || z > 1 ) return 0;
        int i, j, k;

        i = getContainingIndex(x, getXSize());
        j = getContainingIndex(y, getYSize());
        k = getContainingIndex(z, getZSize());

        return getVoxel(i, j, k);
    }

    /**
    Given current voxelset geometric space (cube from <-1, -1, -1> to
    <1, 1, 1>), current voxelset size, and cell position to a voxel; this
    methods gives the voxel value with a position corresponding to coordinate
    <x, y, z> (inside voxel space cube).
    @param p
    @return voxel value for given point in space
    */
    public int getVoxelAtPosition(Vector3Dd p)
    {
        if ( p.x() < -1 || p.x() > 1 || p.y() < -1 || p.y() > 1 || p.z() < -1 || p.z() > 1 ) return 0;
        int i, j, k;

        i = getContainingIndex(p.x(), getXSize());
        j = getContainingIndex(p.y(), getYSize());
        k = getContainingIndex(p.z(), getZSize());

        return getVoxel(i, j, k);
    }

    /**
    Given current voxelset geometric space (cube from <-1, -1, -1> to
    <1, 1, 1>), current voxelset size, and cell position to a voxel; this
    methods puts the voxel value with a position corresponding to coordinate
    <x, y, z> (inside voxel space cube).
    @param x
    @param y
    @param z
    @param val
    */
    public void putVoxelAtPosition(double x, double y, double z, byte val)
    {
        if ( x < -1 || x > 1 || y < -1 || y > 1 || z < -1 || z > 1 ) return;
        int i, j, k;

        i = getContainingIndex(x, getXSize());
        j = getContainingIndex(y, getYSize());
        k = getContainingIndex(z, getZSize());

        putVoxel(i, j, k, val);
    }

    /**
    Given current voxelset geometric space (cube from <-1, -1, -1> to
    <1, 1, 1>), current voxelset size, and cell position to a voxel; this
    methods puts the voxel value with a position corresponding to coordinate
    <x, y, z> (inside voxel space cube).
    @param p
    @param val
    */
    public void putVoxelAtPosition(Vector3Dd p, byte val)
    {
        if ( p.x() < -1 || p.x() > 1 || p.y() < -1 || p.y() > 1 || p.z() < -1 || p.z() > 1 ) return;
        int i, j, k;

        i = getContainingIndex(p.x(), getXSize());
        j = getContainingIndex(p.y(), getYSize());
        k = getContainingIndex(p.z(), getZSize());

        putVoxel(i, j, k, val);
    }

    public int getVoxel(int x, int y, int z)
    {
        try {
            /// BORROW: element of `data`; valid in this method.
            IndexedColorImageUncompressed sliceRef = data.get(z);
            return sliceRef.getPixel(x, y);
        }
        catch ( Exception e ) {
            //
        }
        return 0;
    }

    @Override
    public void getBounds(GeometryBounds result)
    {
        result.setFinite(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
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
        double minMax[];

        minMax = new double[6];
        minMax[0] = -1.0;
        minMax[1] = -1.0;
        minMax[2] = -1.0;
        minMax[3] = 1.0;
        minMax[4] = 1.0;
        minMax[5] = 1.0;
        return minMax;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    @param inOut_Ray
    @return the ray with the distance to the first filled voxel hit, or null
    if no filled voxel is hit
    */
    /// OWN (return): new object; the caller holds it.
    public Ray doIntersectionFirstHit(Ray inOut_Ray) {
        RayHit hit = new RayHit();
        if ( doIntersectionFirstHit(inOut_Ray, hit) ) {
            return hit.getRay();
        }
        return null;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit. The volume is seen as the union of the
    cubes of its filled voxels (see `isFilled`), and the ray hits the first
    face through which it enters one of them. A ray starting inside a filled
    voxel does not hit the voxels it leaves: as with the other solids, only
    the surface it enters counts.

    The voxels are visited in the order the ray crosses them, as the uniform
    grid traversal of [SNYD1987] (with the incremental formulation of
    [AMAN1987]), so the cost grows with the number of voxels crossed, not
    with the number of voxels of the volume.
    @param inRay ray in the space of the volume
    @param outHitRef receives the hit, or null if only the test is needed
    @return true if the ray hits a filled voxel
    */
    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        VoxelFaceHit hit = traceFirstFilledVoxel(inRay);

        if ( hit == null ) {
            return false;
        }
        if ( outHitRef != null ) {
            if ( outHitRef.shouldStoreRay() || outHitRef.needsAnySurfaceData() ) {
                Ray hitRay = inRay.withT(hit.t());
                outHitRef.setRay(hitRay);
                if ( outHitRef.needsAnySurfaceData() ) {
                    fillSurfaceData(hitRay, hit, outHitRef);
                    outHitRef.setRay(hitRay);
                }
            }
            else {
                outHitRef.setHitDistance(hit.t());
            }
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inRay ray (in the space of the volume) whose first hit is described
    @param inT distance to the hit
    @param outDataRef receives the point, normal, texture coordinates and
    tangent of the hit
    */
    /// BORROW: `outDataRef`: valid during the call.
    public void
    doExtraInformation(Ray inRay, 
        double inT,
        RayHit outDataRef) {
        VoxelFaceHit hit = traceFirstFilledVoxel(inRay);

        if ( hit != null ) {
            fillSurfaceData(inRay.withT(hit.t()), hit, outDataRef);
        }
    }

    /**
    Face of a voxel entered by a ray.
    @param t distance along the ray to the face
    @param axis axis perpendicular to the face (0: x, 1: y, 2: z)
    @param side sign of the outer normal of the face along its axis
    */
    private record VoxelFaceHit(double t, int axis, int side)
    {
    }

    /**
    Finds the face of the first filled voxel entered by the ray: clips the
    ray against the cube <-1, -1, -1>-<1, 1, 1> and visits the voxels it
    crosses, as `VoxelGrid.gridIntersect` of [SNYD1987]. For each axis,
    `tNext` is the distance to the next voxel boundary along that axis and
    `tDelta` the distance between two boundaries; each step moves to the
    voxel whose boundary is nearest.
    @param ray ray in the space of the volume
    @return the face entered, or null if the ray enters no filled voxel
    */
    private VoxelFaceHit traceFirstFilledVoxel(Ray ray)
    {
        int[] size = { getXSize(), getYSize(), getZSize() };

        if ( size[0] <= 0 || size[1] <= 0 || size[2] <= 0 || ray == null ) {
            return null;
        }

        Vector3Dd o = ray.getOrigin();
        Vector3Dd d = ray.getDirection();
        double[] origin = { o.x(), o.y(), o.z() };
        double[] direction = { d.x(), d.y(), d.z() };
        double[] cellSize = new double[3];
        double tEnter = Double.NEGATIVE_INFINITY;
        double tExit = Double.POSITIVE_INFINITY;
        int enterAxis = 0;
        int i;

        //- Clip the ray against the volume cube (slabs method) ------------
        for ( i = 0; i < 3; i++ ) {
            cellSize[i] = 2.0 / size[i];
            if ( Math.abs(direction[i]) < PARALLEL_EPSILON ) {
                if ( origin[i] < -1.0 || origin[i] > 1.0 ) {
                    return null;
                }
                continue;
            }
            double t1 = (-1.0 - origin[i]) / direction[i];
            double t2 = (1.0 - origin[i]) / direction[i];
            double tNear = Math.min(t1, t2);
            double tFar = Math.max(t1, t2);
            if ( tNear > tEnter ) {
                tEnter = tNear;
                enterAxis = i;
            }
            tExit = Math.min(tExit, tFar);
        }
        if ( tExit < Math.max(tEnter, 0.0) ) {
            return null;
        }
        boolean startsInside = tEnter < 0.0;
        double t = startsInside ? 0.0 : tEnter;

        //- Setup of the traversal, from the voxel where the ray starts ----
        int[] g = new int[3];
        int[] step = new int[3];
        double[] tDelta = new double[3];
        double[] tNext = new double[3];

        for ( i = 0; i < 3; i++ ) {
            double p = origin[i] + t * direction[i];
            g[i] = (int)Math.floor((p + 1.0) / cellSize[i]);
            if ( g[i] < 0 ) {
                g[i] = 0;
            }
            if ( g[i] >= size[i] ) {
                g[i] = size[i] - 1;
            }
            if ( direction[i] > PARALLEL_EPSILON ) {
                step[i] = 1;
                tDelta[i] = cellSize[i] / direction[i];
                tNext[i] = (-1.0 + (g[i] + 1) * cellSize[i] - origin[i]) / direction[i];
            }
            else if ( direction[i] < -PARALLEL_EPSILON ) {
                step[i] = -1;
                tDelta[i] = cellSize[i] / -direction[i];
                tNext[i] = (-1.0 + g[i] * cellSize[i] - origin[i]) / direction[i];
            }
            else {
                step[i] = 0;
                tDelta[i] = Double.POSITIVE_INFINITY;
                tNext[i] = Double.POSITIVE_INFINITY;
            }
        }

        boolean previousFilled = isFilled(g[0], g[1], g[2]);
        if ( previousFilled && !startsInside ) {
            return new VoxelFaceHit(t, enterAxis, direction[enterAxis] > 0 ? -1 : 1);
        }

        //- Visit the voxels crossed by the ray -----------------------------
        while ( true ) {
            int axis;
            if ( tNext[0] <= tNext[1] && tNext[0] <= tNext[2] ) {
                axis = 0;
            }
            else if ( tNext[1] <= tNext[2] ) {
                axis = 1;
            }
            else {
                axis = 2;
            }
            if ( tNext[axis] > tExit ) {
                return null;
            }
            double tCell = tNext[axis];
            g[axis] += step[axis];
            tNext[axis] += tDelta[axis];
            if ( g[axis] < 0 || g[axis] >= size[axis] ) {
                return null;
            }
            boolean filled = isFilled(g[0], g[1], g[2]);
            if ( filled && !previousFilled ) {
                return new VoxelFaceHit(tCell, axis, -step[axis]);
            }
            previousFilled = filled;
        }
    }

    /**
    Fills the surface data of a hit on a voxel face: the point, the normal of
    the face, texture coordinates spanning the volume along the two axes of
    the face, and a tangent along the first of them.
    */
    /// BORROW: `outDataRef`: valid during the call.
    private static void fillSurfaceData(Ray hitRay, VoxelFaceHit hit,
                                        RayHit outDataRef)
    {
        Vector3Dd p = hitRay.getOrigin().add(
            hitRay.getDirection().multiply(hit.t()));
        double[] coordinates = { p.x(), p.y(), p.z() };
        double[] normal = new double[3];
        double[] tangent = new double[3];
        int uAxis = (hit.axis() + 1) % 3;
        int vAxis = (hit.axis() + 2) % 3;

        normal[hit.axis()] = hit.side();
        tangent[uAxis] = 1.0;
        if ( outDataRef.needsPoint() ) {
            outDataRef.setPoint(p);
        }
        if ( outDataRef.needsNormal() ) {
            outDataRef.setNormal(new Vector3Dd(normal[0], normal[1], normal[2]));
        }
        if ( outDataRef.needsTextureCoordinates() ) {
            outDataRef.setU((coordinates[uAxis] + 1.0) / 2.0);
            outDataRef.setV((coordinates[vAxis] + 1.0) / 2.0);
        }
        if ( outDataRef.needsTangent() ) {
            outDataRef.setTangent(new Vector3Dd(tangent[0], tangent[1], tangent[2]));
        }
    }

    /**
    Current method creates a transformation matrix that represent the
    coordinate change from voxel volume cube <-1, -1, -1>-<1, 1, 1> to
    the bounding box recieved in `minmaxRef`.
    @param minmaxRef
    @return a new Matrix4x4d for coordinate mapping between volume and
    world coordinates
    */
    /// BORROW: `minmaxRef`: valid during the call.
    public static Matrix4x4d
    getTransformFromVoxelFrameToMinMax(double minmaxRef[])
    {
        Matrix4x4d M;
        Matrix4x4d S, T1, T2;
        double greaterScale, sx, sy, sz;

        sx = minmaxRef[3]-minmaxRef[0];
        sy = minmaxRef[4]-minmaxRef[1];
        sz = minmaxRef[5]-minmaxRef[2];
        greaterScale = sx;
        if ( sy > greaterScale ) {
            greaterScale = sy;
        }
        if ( sz > greaterScale ) {
            greaterScale = sz;
        }

        S = new Matrix4x4d();
        S = S.scale(greaterScale/2, greaterScale/2, greaterScale/2);

        T1 = new Matrix4x4d();
        T1 = T1.translation(1, 1, 1);
        T2 = new Matrix4x4d();
        T2 = T2.translation(minmaxRef[0]-(greaterScale-sx)/2,
                       minmaxRef[1]-(greaterScale-sy)/2,
                       minmaxRef[2]-(greaterScale-sz)/2);

        M = T2.multiply(S.multiply(T1));
        return M;
    }

    /**
    Check the general interface contract in superclass method
    Solid.doCenterOfMass
    @return new Vector3Dd containing volume center of mass
    */
    @Override
    public Vector3Dd doCenterOfMass() {
        Vector3Dd p;
        double cmx = 0;
        double cmy = 0;
        double cmz = 0;
        double mi; // Maximum mass of one voxel (linear to voxel density)
        double M = 0;  // Total mass for current voxel volume
        int x, y, z;

        for ( x = 0; x < getXSize(); x++ ) {
            for ( y = 0; y < getYSize(); y++ ) {
                for ( z = 0; z < getZSize(); z++ ) {
                    // mi goes from 0 to 1
                    mi = (double)(getVoxel(x, y, z)) / 255.0;
                    M += mi;
                    p = getVoxelPosition(x, y, z);
                    cmx += mi * p.x();
                    cmy += mi * p.y();
                    cmz += mi * p.z();
                }
            }
        }

        if ( Math.abs(M) < VSDK.EPSILON ) {
            return new Vector3Dd(0, 0, 0);
        }

        return new Vector3Dd(cmx / M, cmy / M, cmz / M);
    }


    //= Boundary representation =============================================

    /// The default export samples at most this number of voxels along each
    /// axis
    public static final int DEFAULT_EXPORT_MAXIMUM_SAMPLES = 32;

    /**
    Polyhedral approximation sampling at most
    `DEFAULT_EXPORT_MAXIMUM_SAMPLES` voxels along each axis (see
    `exportToPolyhedralBoundedSolid(int)`).
    */
    /// OWN (return): new solid or null; the caller holds it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    @Override
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        int largest = Math.max(getXSize(), Math.max(getYSize(), getZSize()));
        return exportToPolyhedralBoundedSolid(Math.max(1,
            (largest + DEFAULT_EXPORT_MAXIMUM_SAMPLES - 1) /
            DEFAULT_EXPORT_MAXIMUM_SAMPLES));
    }

    /**
    Polyhedral approximation of the voxels that reach the threshold, built
    with Euler operators by `PolyhedralBoundedSolidFieldConstructions`: the
    voxel values are taken as samples at the voxel centers (the field is
    `threshold - 0.5 - value`, negative for the filled voxels), surrounded by
    a layer of empty samples, so the surface is closed and passes half way
    between filled and empty voxel centers.
    @param step sampling step (at least 1): 1 uses every voxel, 2 every other
    one along each axis, and so on, for coarser approximations
    @return a new polyhedral approximation, or null if there are no filled
    voxels
    */
    /// OWN (return): new solid, null when it can not be built; the caller holds it.
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid(int step)
    {
        int xs = getXSize();
        int ys = getYSize();
        int zs = getZSize();
        if ( xs <= 0 || ys <= 0 || zs <= 0 ) {
            return null;
        }
        if ( step < 1 ) {
            step = 1;
        }
        int sx = (xs + step - 1) / step;
        int sy = (ys + step - 1) / step;
        int sz = (zs + step - 1) / step;
        int nx = sx + 2;
        int ny = sy + 2;
        int nz = sz + 2;
        double[] values = new double[nx * ny * nz];
        double level = threshold - 0.5;

        for ( int k = 0; k < nz; k++ ) {
            for ( int j = 0; j < ny; j++ ) {
                for ( int i = 0; i < nx; i++ ) {
                    double value = 1.0;
                    if ( i > 0 && j > 0 && k > 0 &&
                         i < nx - 1 && j < ny - 1 && k < nz - 1 ) {
                        value = level - getVoxel((i - 1) * step, (j - 1) * step,
                            (k - 1) * step);
                    }
                    values[i + nx * (j + ny * k)] = value;
                }
            }
        }

        // Samples at the voxel centers (see getVoxelPosition), one step
        // before the first one for the empty layer
        Vector3Dd spacing = new Vector3Dd(2.0 * step / xs, 2.0 * step / ys,
            2.0 * step / zs);
        Vector3Dd origin = new Vector3Dd(
            (0.5 / xs) * 2 - 1 - spacing.x(),
            (0.5 / ys) * 2 - 1 - spacing.y(),
            (0.5 / zs) * 2 - 1 - spacing.z());
        return PolyhedralBoundedSolidFieldConstructions.createFromSampledField(
            nx, ny, nz, origin, spacing, values);
    }
}
