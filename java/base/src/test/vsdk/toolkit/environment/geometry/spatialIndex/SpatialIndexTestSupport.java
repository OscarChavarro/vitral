package vsdk.toolkit.environment.geometry.spatialIndex;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
Scenes of triangles, random rays and queries shared by the tests of the
spatial indexes.
*/
public final class SpatialIndexTestSupport
{
    private SpatialIndexTestSupport()
    {
    }

    // Deterministic generator, so that every run builds the same scene and rays
    // (cpp unsigned int arithmetic: the int wraps the same way)
    public static final class Sequence {
        private int state;

        public Sequence(int seed)
        {
            state = seed;
        }

        public double next()
        {
            state = state * 1664525 + 1013904223;
            return (double)(state >>> 8) / (double)(1 << 24);
        }
    }

    // A scene of single precision triangles with padded boxes, as an RPK scene
    // gives its faces to the index
    public static final class Scene {
        private final ArrayList<PlanarFace> faces = new ArrayList<>();
        private final ArrayList<Double> boxes = new ArrayList<>();

        public void add(Vector3Dd a, Vector3Dd b, Vector3Dd c)
        {
            final Vector3Dd[] p = {a, b, c};
            faces.add(new PlanarFace(3, p));
            final double padding = 1e-4;
            final Vector3Dd[] v = {a, b, c};
            double[] lo = {1e30, 1e30, 1e30};
            double[] hi = {-1e30, -1e30, -1e30};
            for ( int i = 0; i < 3; i++ ) {
                final double[] q = {v[i].x(), v[i].y(), v[i].z()};
                for ( int k = 0; k < 3; k++ ) {
                    lo[k] = q[k] < lo[k] ? q[k] : lo[k];
                    hi[k] = q[k] > hi[k] ? q[k] : hi[k];
                }
            }
            for ( int k = 0; k < 3; k++ ) {
                boxes.add(lo[k] - padding);
            }
            for ( int k = 0; k < 3; k++ ) {
                boxes.add(hi[k] + padding);
            }
        }

        public PlanarFace face(int i)
        {
            return faces.get(i);
        }

        public int size()
        {
            return faces.size();
        }

        public ArrayList<Double> getBoxes()
        {
            return boxes;
        }
    }

    public static Scene randomTriangles(int count, int seed)
    {
        Scene scene = new Scene();
        Sequence s = new Sequence(seed);
        for ( int i = 0; i < count; i++ ) {
            final double cx = (double)(10.0 * s.next());
            final double cy = (double)(10.0 * s.next());
            final double cz = (double)(10.0 * s.next());
            final Vector3Dd a = new Vector3Dd(cx, cy, cz);
            final Vector3Dd b = new Vector3Dd(cx + (double)(s.next()), cy + (double)(0.2 * s.next()), cz + (double)(0.5 * s.next()));
            final Vector3Dd c = new Vector3Dd(cx + (double)(0.3 * s.next()), cy + (double)(s.next()), cz + (double)(0.4 * s.next()));
            scene.add(a, b, c);
        }
        return scene;
    }

    // The exact test of the caller: PlanarFace.rayHit on the single precision
    // ray, both sides accepted, with an optional excluded face and the lowest id
    // winning ties, as brute force
    public static final class FaceRayTest implements PrimitiveRayTest {
        private final Scene scene;
        private final Vector3Dd origin;
        private final Vector3Dd direction;
        private final int excluded;
        private int acceptedPrimitive;

        public FaceRayTest(Scene inScene, Vector3Dd inOrigin, Vector3Dd inDirection, int inExcluded)
        {
            scene = inScene;
            origin = inOrigin;
            direction = inDirection;
            excluded = inExcluded;
            acceptedPrimitive = -1;
        }

        @Override
        public boolean test(int primitive, double minimumT, double maximumT, double[] hitT)
        {
            if ( primitive == excluded ) {
                return false;
            }
            PlanarFace.RayHit hit = new PlanarFace.RayHit();
            if ( !scene.face(primitive).rayHit(origin, direction, true, true,
                    (double)minimumT, (double)maximumT, hit) ) {
                return false;
            }
            final double t = hit.getDistance();
            if ( t == maximumT && acceptedPrimitive >= 0 && primitive > acceptedPrimitive ) {
                return false;
            }
            acceptedPrimitive = primitive;
            hitT[0] = t;
            return true;
        }
    }

    public static Ray affineRay(Vector3Dd origin, Vector3Dd direction)
    {
        return Ray.fromAffine(new Vector3Dd(origin.x(), origin.y(), origin.z()),
            new Vector3Dd(direction.x(), direction.y(), direction.z()));
    }

    public static final class Answer {
        public boolean hit;
        public int primitive;
        public double parameter;
    }

    public static Answer ask(SpatialIndex index, Scene scene, Vector3Dd origin, Vector3Dd direction,
        double minimumT, double maximumT, SpatialQueryMode mode,
        SpatialIndexWorkspace workspace)
    {
        return ask(index, scene, origin, direction, minimumT, maximumT, mode, workspace, -1);
    }

    public static Answer ask(SpatialIndex index, Scene scene, Vector3Dd origin, Vector3Dd direction,
        double minimumT, double maximumT, SpatialQueryMode mode,
        SpatialIndexWorkspace workspace, int excluded)
    {
        FaceRayTest test = new FaceRayTest(scene, origin, direction, excluded);
        final SpatialQueryResult result = index.query(affineRay(origin, direction), minimumT, maximumT, mode, test, workspace);
        Answer answer = new Answer();
        answer.hit = result.hasHit();
        answer.primitive = result.getPrimitive();
        answer.parameter = result.hasHit() ? result.getParameter() : 0.0;
        return answer;
    }

    /** `randomRay(s, &origin, &direction)`: returns {origin, direction} */
    public static Vector3Dd[] randomRay(Sequence s)
    {
        final Vector3Dd origin = new Vector3Dd((double)(-2.0 + 14.0 * s.next()), (double)(-2.0 + 14.0 * s.next()), (double)(-2.0 + 14.0 * s.next()));
        // Not normalized: the index works with the affine parameter of the test
        final Vector3Dd direction = new Vector3Dd((double)(-1.0 + 2.0 * s.next()), (double)(-1.0 + 2.0 * s.next()), (double)(-1.0 + 2.0 * s.next()));
        return new Vector3Dd[] {origin, direction};
    }

    // Union of the boxes of primitives first .. last
    public static void unionBox(Scene scene, int first, int last, double[] box)
    {
        for ( int k = 0; k < 3; k++ ) {
            box[k] = 1e30;
            box[3 + k] = -1e30;
        }
        for ( int i = first; i <= last; i++ ) {
            for ( int k = 0; k < 3; k++ ) {
                final double lo = scene.getBoxes().get(6 * i + k);
                final double hi = scene.getBoxes().get(6 * i + 3 + k);
                box[k] = lo < box[k] ? lo : box[k];
                box[3 + k] = hi > box[3 + k] ? hi : box[3 + k];
            }
        }
    }

    // A scene of small clusters of triangles (as the objects of an RPK scene),
    // the cluster sizes cycling through 1 .. 8 and 15, plus a few large
    // triangles; and the group tree a grid is built from: the root holds one
    // group per cluster, then the large triangles as primitives of their own
    public static final class ClusteredScene {
        private final Scene scene;
        private final SpatialGroupTree tree;

        public ClusteredScene(int seed)
        {
            scene = new Scene();
            Sequence s = new Sequence(seed);
            ArrayList<Integer> clusterFirst = new ArrayList<>();
            for ( int c = 0; c < 60; c++ ) {
                final int count = c % 9 == 8 ? 15 : 1 + c % 8;
                clusterFirst.add(scene.size());
                final double cx = 10.0 * s.next();
                final double cy = 10.0 * s.next();
                final double cz = 10.0 * s.next();
                for ( int i = 0; i < count; i++ ) {
                    final double x = (double)(cx + 0.4 * s.next());
                    final double y = (double)(cy + 0.4 * s.next());
                    final double z = (double)(cz + 0.4 * s.next());
                    scene.add(new Vector3Dd(x, y, z),
                        new Vector3Dd(x + (double)(0.2 * s.next()), y + (double)(0.05 * s.next()), z + (double)(0.1 * s.next())),
                        new Vector3Dd(x + (double)(0.05 * s.next()), y + (double)(0.2 * s.next()), z + (double)(0.1 * s.next())));
                }
            }
            clusterFirst.add(scene.size());
            final int firstLarge = scene.size();
            for ( int i = 0; i < 6; i++ ) {
                final double z = (double)(10.0 * s.next());
                scene.add(new Vector3Dd(-1.0, -1.0, z), new Vector3Dd(11.0, -1.0, z + 0.5), new Vector3Dd(5.0, 11.0, z - 0.5));
            }

            double[] box = new double[6];
            unionBox(scene, 0, scene.size() - 1, box);
            tree = new SpatialGroupTree(scene.getBoxes(), box);
            for ( int c = 0; c + 1 < clusterFirst.size(); c++ ) {
                unionBox(scene, clusterFirst.get(c), clusterFirst.get(c + 1) - 1, box);
                final int group = tree.addGroup(0, box);
                for ( int i = clusterFirst.get(c); i < clusterFirst.get(c + 1); i++ ) {
                    tree.addPrimitive(group, i);
                }
            }
            for ( int i = firstLarge; i < scene.size(); i++ ) {
                tree.addPrimitive(0, i);
            }
        }

        public Scene getScene()
        {
            return scene;
        }

        public SpatialGroupTree getTree()
        {
            return tree;
        }
    }
}
