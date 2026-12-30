package vsdk.toolkit.render.globalIllumination.galerkin;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryNodeKind;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRadiometry;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinRayExclusions;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;

/**
A small scene for the tests of the Galerkin solvers: planar faces of gray
diffuse materials, the geometry hierarchies over them, and a visibility query
that tests every face against every ray (no spatial index), so that what it
answers depends only on PlanarFace.rayHit.
*/
public final class GalerkinTestScene {
    private static final class Workspace extends GalerkinVisibilityWorkspace {
    }

    private static final class EveryFace extends GalerkinVisibilityQuery {
        private final GalerkinFaceTable faces;

        EveryFace(GalerkinFaceTable inFaces) {
            faces = inFaces;
        }

        @Override
        public GalerkinVisibilityWorkspace newWorkspace() {
            return new Workspace();
        }

        @Override
        public int anyFrontFaceHit(
            Ray ray,
            double minimumDistance,
            double[] maximumDistance,
            GalerkinRayExclusions exclusions,
            GalerkinVisibilityWorkspace workspace)
        {
            for ( int i = 0; i < faces.getNumberOfFaces(); i++ ) {
                final PlanarFace.RayHit hit = new PlanarFace.RayHit();
                if ( !exclusions.excludesFace(i)
                  && faces.getFace(i).rayHit(
                        ray.getOrigin(), ray.getDirection(), true, false, minimumDistance, maximumDistance[0], hit) ) {
                    maximumDistance[0] = hit.getDistance();
                    return i;
                }
            }
            return -1;
        }
    }

    private final GalerkinFaceTable faces;
    private final GalerkinGeometryTable geometries;
    private final EveryFace visibility;
    private final ArrayList<PatchMesh> meshes;

    public GalerkinTestScene() {
        faces = new GalerkinFaceTable();
        geometries = new GalerkinGeometryTable();
        visibility = new EveryFace(faces);
        meshes = new ArrayList<>();
    }

    /** The form factor between two parallel, facing unit squares at distance 1 */
    public static double parallelSquares() {
        return 0.1998244;
    }

    /** The form factor between two perpendicular unit squares that share an edge */
    public static double perpendicularSquares() {
        return 0.2000438;
    }

    public GalerkinFaceTable getFaces() {
        return faces;
    }

    public GalerkinGeometryTable getGeometries() {
        return geometries;
    }

    public GalerkinVisibilityQuery getVisibility() {
        return visibility;
    }

    public ArrayList<PatchMesh> getMeshes() {
        return meshes;
    }

    /**
    Adds the parallelogram of a corner and its two edges, whose front side is
    the one of edge1 x edge2. An emittance above zero makes it a light source.
    Returns its face index
    */
    public int addRectangle(
        final Vector3Dd corner,
        final Vector3Dd edge1,
        final Vector3Dd edge2,
        double reflectance,
        double emittance)
    {
        final Vector3Dd[] positions = {corner, corner.add(edge1), corner.add(edge1).add(edge2), corner.add(edge2)};
        return add(new PlanarFace(4, positions), reflectance, emittance);
    }

    /** Adds a triangle, counterclockwise seen from its front side */
    public int addTriangle(final Vector3Dd a, final Vector3Dd b, final Vector3Dd c, double reflectance, double emittance) {
        final Vector3Dd[] positions = {a, b, c};
        return add(new PlanarFace(3, positions), reflectance, emittance);
    }

    /** A square parallel to z = 0 that faces up, of minimum corner (x, y, z) */
    public int addFloor(double x, double y, double z, double side, double reflectance, double emittance) {
        return addRectangle(new Vector3Dd(x, y, z), new Vector3Dd(side, 0, 0), new Vector3Dd(0, side, 0), reflectance, emittance);
    }

    /** A square parallel to z = 0 that faces down, of minimum corner (x, y, z) */
    public int addCeiling(double x, double y, double z, double side, double reflectance, double emittance) {
        return addRectangle(new Vector3Dd(x, y, z), new Vector3Dd(0, side, 0), new Vector3Dd(side, 0, 0), reflectance, emittance);
    }

    /** The six faces of the unit cube seen from inside, all alike */
    public void addRoom(double reflectance, double emittance) {
        addFloor(0, 0, 0, 1, reflectance, emittance);
        addCeiling(0, 0, 1, 1, reflectance, emittance);
        addRectangle(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1), reflectance, emittance);
        addRectangle(new Vector3Dd(1, 0, 0), new Vector3Dd(0, 0, 1), new Vector3Dd(0, 1, 0), reflectance, emittance);
        addRectangle(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), new Vector3Dd(1, 0, 0), reflectance, emittance);
        addRectangle(new Vector3Dd(0, 1, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 0, 1), reflectance, emittance);
    }

    public int add(final PlanarFace face, double reflectance, double emittance) {
        final int index = faces.getNumberOfFaces();
        faces.addFace(
            index, face,
            new ColorRgb(reflectance, reflectance, reflectance),
            new ColorRgb(emittance, emittance, emittance),
            emittance > 0.0, -1);
        return index;
    }

    /** Adds a primitive node of the kind given with the faces first to last */
    public int addPrimitive(GalerkinGeometryNodeKind kind, int first, int last) {
        AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox.empty();
        ArrayList<Integer> items = new ArrayList<>();
        for ( int i = first; i <= last; i++ ) {
            bounds = bounds.enclosing(faces.getBounds(i));
            items.add(i);
        }
        final int node = geometries.addNode(kind, true, bounds, first, last);
        geometries.setItems(node, items);
        return node;
    }

    /** Adds an aggregate of the nodes first to last, whose faces are consecutive */
    public int addAggregate(int first, int last) {
        AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox.empty();
        ArrayList<Integer> items = new ArrayList<>();
        for ( int i = first; i <= last; i++ ) {
            bounds = bounds.enclosing(geometries.getBounds(i));
            items.add(i);
        }
        final int node = geometries.addNode(
            GalerkinGeometryNodeKind.AGGREGATE, true, bounds,
            geometries.getFirstFace(first), geometries.getLastFace(last));
        geometries.setItems(node, items);
        return node;
    }

    /**
    Makes the hierarchies: an aggregate of face sets of facesPerSet
    consecutive faces each, root of the clusters and of the scene
    */
    public void groupFaces(int facesPerSet) {
        int numberOfSets = 0;
        for ( int first = 0; first < faces.getNumberOfFaces(); first += facesPerSet ) {
            final int end = first + facesPerSet;
            addPrimitive(
                GalerkinGeometryNodeKind.FACE_SET, first,
                (end < faces.getNumberOfFaces() ? end : faces.getNumberOfFaces()) - 1);
            numberOfSets++;
        }
        final int root = addAggregate(0, numberOfSets - 1);
        geometries.setClusterRoot(root);
        geometries.addToSceneWorld(root);
    }

    /** Makes the triangle mesh of every face; the emitters are of material 1, the others of material 0 */
    public void buildMeshes() {
        int[] nextElementId = {0};
        for ( int i = 0; i < faces.getNumberOfFaces(); i++ ) {
            meshes.add(new PatchMesh(faces, i, faces.isLightSource(i) ? 1 : 0, i, nextElementId));
        }
    }

    /** Gives the scene to a solver */
    public void bind(GalerkinSolver solver) {
        solver.setFaces(faces);
        solver.setGeometries(geometries);
        solver.setRadiometry(GalerkinRadiometry.fromFaces(faces));
        solver.setVisibility(visibility, null);
    }
}
