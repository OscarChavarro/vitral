package vsdk.toolkit.environment.scene;

import java.util.List;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRangeRayTest;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryResult;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.material.SimpleMaterial;

/**
The bodies of a `SimpleScene` as a `PreparedScene`, primitive i being body i,
with the table that gives the appearance of each material index.

With `VOXEL_GRID`, `transmittance` needs a workspace of the size of the scene,
that `RayQueryWorkspace` does not have: use the other methods for bodies.

Immutable: it holds the state of the bodies when it was built, and
`isUpToDate` tells whether they are still the same. The bodies are borrowed.

Java adaptation: the tests of a known type of primitive, templates in cpp,
receive the type as a parameter, a constant in each call. cpp also separates
the tables from their neighbours in the heap with a cache line of padding; the
layout of the Java heap belongs to the virtual machine, so there is none here.
*/
public final class PreparedSimpleScene {
    /** Type of a primitive: its ray test is answered by the body itself */
    public static final int BODY = 0;
    /** Type of a primitive: its ray test is answered with the table of spheres */
    public static final int SPHERE = 1;

    private static final RayCrossingQuery FORWARD = new RayCrossingQuery(0, Double.POSITIVE_INFINITY);

    private final PreparedScene scene;
    private final SimpleBody[] bodies;
    private final long[] bodyVersions;
    private final SurfaceAppearance[] appearances;
    private final double[] spheres; // Center and radius of each body of type SPHERE

    /** The exact test of the bodies of a type, for `testRuns` (cpp: a template method) */
    private interface BodyTest {
        /** @param hitT one-element holder of the distance of an accepted hit */
        boolean testPrimitive(int type, int primitive, double minimumT, double maximumT, double[] hitT);
    }

    /** `PreparedSimpleScene(inBodies, SceneIndexMethod.BRUTE_FORCE)` (cpp default argument) */
    public PreparedSimpleScene(List<SimpleBody> inBodies)
    {
        this(inBodies, SceneIndexMethod.BRUTE_FORCE);
    }

    public PreparedSimpleScene(List<SimpleBody> inBodies, SceneIndexMethod indexMethod)
    {
        // Only the bodies that exist are primitives; a list may have null entries
        int numberOfBodies = 0;
        int numberOfAppearances = 0;
        for ( SimpleBody body : inBodies ) {
            if ( body != null ) {
                numberOfBodies++;
                numberOfAppearances += body.getNumberOfAppearances();
            }
        }
        scene = new PreparedScene();
        bodies = new SimpleBody[numberOfBodies];
        bodyVersions = new long[numberOfBodies];
        appearances = new SurfaceAppearance[numberOfAppearances];
        spheres = new double[4 * numberOfBodies];

        int n = 0;
        int firstAppearance = 0;
        for ( SimpleBody body : inBodies ) {
            if ( body == null ) {
                continue;
            }
            final double[] box = new double[6];
            final boolean hasBox = indexMethod != SceneIndexMethod.BRUTE_FORCE && finiteBounds(body, box);
            final double[] sphere = {0, 0, 0, 0};
            final int type = body.queryTranslatedSphere(sphere) ? SPHERE : BODY;
            System.arraycopy(sphere, 0, spheres, 4 * n, 4);
            scene.addPrimitive(type, hasBox ? box : null, firstAppearance);
            bodies[n] = body;
            bodyVersions[n] = body.getModificationVersion();
            for ( int j = 0; j < body.getNumberOfAppearances(); j++ ) {
                appearances[firstAppearance] = body.getAppearance(j);
                firstAppearance++;
            }
            n++;
        }
        scene.buildIndex(indexMethod);
    }

    /**
    @return true if the body has finite bounds, copied to `box`
    */
    private static boolean finiteBounds(SimpleBody body, double[] box)
    {
        final GeometryBounds bounds = new GeometryBounds();
        body.getWorldBounds(bounds);
        if ( bounds.getKind() != GeometryBounds.Kind.Finite ) {
            return false;
        }
        box[0] = bounds.getMinimum().x();
        box[1] = bounds.getMinimum().y();
        box[2] = bounds.getMinimum().z();
        box[3] = bounds.getMaximum().x();
        box[4] = bounds.getMaximum().y();
        box[5] = bounds.getMaximum().z();
        return true;
    }

    /**
    Ray test of a primitive of a known type: only the bodies without a table
    are asked themselves.
    @param t one-element holder of the distance of the hit
    @param farT scratch
    */
    private static boolean hitBody(int type, PreparedSimpleScene scene, int primitive, Ray ray,
        RayHit candidateHit, RayQueryWorkspace workspace, double[] t, double[] farT)
    {
        if ( type == SPHERE ) {
            return scene.hitSphere(primitive, ray, t, farT);
        }
        candidateHit.resetForDistanceOnly();
        if ( !scene.getBody(primitive).doIntersectionFirstHit(ray, candidateHit, workspace) ) {
            return false;
        }
        t[0] = candidateHit.getHitDistance();
        return true;
    }

    /** The primitives of a run of one type, in order */
    private static boolean testRun(int type, PreparedScene scene, BodyTest test, int first, int end,
        double minimumT, double[] inOutBestT, boolean anyHit, int[] position, double[] hitT)
    {
        boolean found = false;
        for ( int i = first; i < end; i++ ) {
            if ( test.testPrimitive(type, scene.getPrimitiveAt(i), minimumT, inOutBestT[0], hitT) ) {
                found = true;
                inOutBestT[0] = hitT[0];
                position[0] = i;
                if ( anyHit ) {
                    break;
                }
            }
        }
        return found;
    }

    /**
    The range test of the bodies: one switch per run of bodies of the same type
    @param hitT scratch of the test
    */
    private static boolean testRuns(PreparedSimpleScene bodies, BodyTest test, int first, int count,
        double minimumT, double[] inOutBestT, boolean anyHit, int[] position, double[] hitT)
    {
        final PreparedScene scene = bodies.getScene();
        final int end = first + count;
        boolean found = false;
        for ( int i = first; i < end && !(anyHit && found); ) {
            final int runEnd = scene.getRunEnd(i) < end ? scene.getRunEnd(i) : end;
            switch ( scene.getType(scene.getPrimitiveAt(i)) ) {
                case SPHERE:
                    found |= testRun(SPHERE, scene, test, i, runEnd, minimumT, inOutBestT, anyHit, position, hitT);
                    break;
                default:
                    found |= testRun(BODY, scene, test, i, runEnd, minimumT, inOutBestT, anyHit, position, hitT);
                    break;
            }
            i = runEnd;
        }
        return found;
    }

    /**
    Nearest body: of several at the same distance, the first one of the scene.
    One per thread, set by each query (cpp: a local of the query).
    */
    private static final class ClosestBodyTest implements PrimitiveRangeRayTest, BodyTest {
        private PreparedSimpleScene scene;
        private Ray ray;
        private RayHit candidateHit;
        private RayQueryWorkspace workspace;
        private final double[] hitT = new double[1];
        private final double[] candidateT = new double[1];
        private final double[] farT = new double[1];

        int body;
        int meshIndex;
        int triangleIndex;

        void set(PreparedSimpleScene inScene, Ray inRay, RayHit inCandidateHit, RayQueryWorkspace inWorkspace)
        {
            scene = inScene;
            ray = inRay;
            candidateHit = inCandidateHit;
            workspace = inWorkspace;
            body = -1;
            meshIndex = -1;
            triangleIndex = -1;
        }

        @Override
        public boolean testRange(int first, int count, double minimumT, double[] inOutBestT, boolean anyHit,
            int[] position)
        {
            return testRuns(scene, this, first, count, minimumT, inOutBestT, anyHit, position, hitT);
        }

        @Override
        public boolean testPrimitive(int type, int primitive, double minimumT, double maximumT, double[] outHitT)
        {
            workspace.getStatistics().recordObjectIntersectionTest();
            if ( !hitBody(type, scene, primitive, ray, candidateHit, workspace, candidateT, farT) ) {
                return false;
            }
            if ( !(candidateT[0] > minimumT) || !(candidateT[0] < maximumT || (candidateT[0] == maximumT && primitive < body)) ) {
                return false;
            }
            body = primitive;
            final boolean isBody = type == BODY;
            meshIndex = isBody ? candidateHit.getMeshIndex() : -1;
            triangleIndex = isBody ? candidateHit.getTriangleIndex() : -1;
            outHitT[0] = candidateT[0];
            return true;
        }
    }

    /**
    Accepts the first opaque body, and accumulates the transmission
    coefficients of the other ones. One per thread, set by each query (cpp: a
    local of the query).
    */
    private static final class OpaqueBodyTest implements PrimitiveRangeRayTest, BodyTest {
        private PreparedSimpleScene scene;
        private Ray ray;
        private RayHit candidateHit;
        private RayQueryWorkspace workspace;
        private boolean recordStatistics;
        private final double[] hitT = new double[1];
        private final double[] candidateT = new double[1];
        private final double[] farT = new double[1];

        double factor;

        void set(PreparedSimpleScene inScene, Ray inRay, RayHit inCandidateHit, RayQueryWorkspace inWorkspace,
            boolean inRecordStatistics)
        {
            scene = inScene;
            ray = inRay;
            candidateHit = inCandidateHit;
            workspace = inWorkspace;
            recordStatistics = inRecordStatistics;
            factor = 1.0;
        }

        @Override
        public boolean testRange(int first, int count, double minimumT, double[] inOutBestT, boolean anyHit,
            int[] position)
        {
            return testRuns(scene, this, first, count, minimumT, inOutBestT, anyHit, position, hitT);
        }

        @Override
        public boolean testPrimitive(int type, int primitive, double minimumT, double maximumT, double[] outHitT)
        {
            if ( recordStatistics ) {
                workspace.getStatistics().recordShadowRay();
            }
            if ( !hitBody(type, scene, primitive, ray, candidateHit, workspace, candidateT, farT) ) {
                return false;
            }
            if ( candidateT[0] <= minimumT || candidateT[0] >= maximumT ) {
                return false;
            }
            final SimpleMaterial material = scene.getBodyAppearance(primitive).getMaterial();
            final double kt = material != null ? material.getRefractionCoefficient() : 0.0;
            if ( kt <= 0.0 ) {
                factor = 0.0;
                outHitT[0] = candidateT[0];
                return true;
            }
            factor *= kt;
            return false;
        }
    }

    public PreparedScene getScene()
    {
        return scene;
    }

    public int getNumberOfBodies()
    {
        return bodies.length;
    }

    public SimpleBody getBody(int i)
    {
        return bodies[i];
    }

    /**
    @param t one-element holder of the distance of the hit
    @param farT one-element scratch
    @return true if a body of type SPHERE is hit in [0, infinity), at `t`
    */
    public boolean hitSphere(int body, Ray ray, double[] t, double[] farT)
    {
        final int sphere = 4 * body;
        return Sphere.intersectionRoots(
            ray.getOrigin().subtract(new Vector3Dd(spheres[sphere], spheres[sphere + 1], spheres[sphere + 2])),
            ray.getDirection(), spheres[sphere + 3], FORWARD, t, farT) != 0;
    }

    public int getNumberOfAppearances()
    {
        return appearances.length;
    }

    /** @return the appearance of a material index of this scene */
    public SurfaceAppearance getAppearance(int materialIndex)
    {
        return appearances[materialIndex];
    }

    /** @return the appearance of the body itself (not of its CSG leaves) */
    public SurfaceAppearance getBodyAppearance(int body)
    {
        return appearances[scene.getFirstMaterialIndex(body)];
    }

    /** @return true if `currentBodies` are these bodies, unmodified */
    public boolean isUpToDate(List<SimpleBody> currentBodies)
    {
        int n = 0;
        double[] sphere = null;
        for ( int i = 0; i < currentBodies.size(); i++ ) {
            final SimpleBody body = currentBodies.get(i);
            if ( body == null ) {
                continue;
            }
            if ( n >= bodies.length || bodies[n] != body || bodyVersions[n] != body.getModificationVersion() ) {
                return false;
            }
            // An edited radius does not change the version of the body
            if ( scene.getType(n) == SPHERE ) {
                if ( sphere == null ) {
                    sphere = new double[4];
                }
                if ( !body.queryTranslatedSphere(sphere) || sphere[3] != spheres[4 * n + 3] ) {
                    return false;
                }
            }
            n++;
        }
        return n == bodies.length;
    }

    /**
    Nearest body along a ray.
    @param minimumDistance hits up to this distance are ignored: the
    tolerance of the integrator against self intersections
    @param outHit receives the distance and the body, mesh and triangle
    indices of the hit (see `resolveSurface` for its surface data)
    @param candidateHit scratch
    @return true if there is a hit
    */
    public boolean closestHit(Ray ray, double minimumDistance, RayHit outHit, RayHit candidateHit,
        RayQueryWorkspace workspace)
    {
        candidateHit.setStoreRay(false);
        workspace.getStatistics().recordSceneTraversal();
        final ClosestBodyTest test =
            workspace.getSpatialIndex().scratch(ClosestBodyTest.class, ClosestBodyTest::new);
        test.set(this, ray, candidateHit, workspace);
        final SpatialQueryResult result = SceneRayQuery.closestHitInRanges(scene, ray, minimumDistance, 1e308, test,
            workspace.getSpatialIndex());
        if ( !result.hasHit() ) {
            return false;
        }
        outHit.resetForDistanceOnly();
        outHit.setHitDistance(result.getParameter());
        outHit.setInstanceIndex(test.body);
        outHit.setMeshIndex(test.meshIndex);
        outHit.setTriangleIndex(test.triangleIndex);
        return true;
    }

    /**
    Computes the surface data of a hit of `closestHit`.
    @param hitRay the traced ray, with the distance of the hit
    @param detailMask data to compute (`RayHit.DETAIL_*`)
    @param outHit receives the data, with a material index of this scene
    */
    public void resolveSurface(Ray hitRay, RayHit firstHit, int detailMask, RayHit outHit)
    {
        final int body = firstHit.getInstanceIndex();
        outHit.reset(detailMask);
        outHit.setRay(hitRay);
        // The primitive of the first-hit query, so the geometry need not search it again
        outHit.setMeshIndex(firstHit.getMeshIndex());
        outHit.setTriangleIndex(firstHit.getTriangleIndex());
        if ( detailMask != RayHit.DETAIL_NONE ) {
            bodies[body].doExtraInformation(hitRay, hitRay.getT(), outHit);
            outHit.setRay(hitRay);
        }
        outHit.setInstanceIndex(body);
        // The body counts its material indices from 0
        final int bodyMaterial = outHit.getMaterialIndex() > 0 ? outHit.getMaterialIndex() : 0;
        outHit.setMaterialIndex(scene.getFirstMaterialIndex(body) + bodyMaterial);
    }

    /**
    Fraction of the light that crosses the bodies found between two distances
    of a ray: 0 as soon as one is opaque, and otherwise the product of the
    transmission coefficients of the bodies.
    */
    public double transmittance(Ray ray, double minimumDistance, double maximumDistance,
        RayHit candidateHit, RayQueryWorkspace workspace, boolean recordStatistics)
    {
        candidateHit.setStoreRay(false);
        final OpaqueBodyTest test =
            workspace.getSpatialIndex().scratch(OpaqueBodyTest.class, OpaqueBodyTest::new);
        test.set(this, ray, candidateHit, workspace, recordStatistics);
        SceneRayQuery.anyHitInRanges(scene, ray, minimumDistance, maximumDistance, test,
            workspace.getSpatialIndex());
        return test.factor;
    }
}
