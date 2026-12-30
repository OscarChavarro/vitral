#ifndef __GALERKIN_TEST_SCENE__
#define __GALERKIN_TEST_SCENE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"

/**
A small scene for the tests of the Galerkin solvers: planar faces of gray
diffuse materials, the geometry hierarchies over them, and a visibility query
that tests every face against every ray (no spatial index), so that what it
answers depends only on PlanarFace::rayHit.
*/
class GalerkinTestScene final {
  public:
    /** The form factor between two parallel, facing unit squares at distance 1 */
    static double parallelSquares() { return 0.1998244; }
    /** The form factor between two perpendicular unit squares that share an edge */
    static double perpendicularSquares() { return 0.2000438; }

  private:
    class Workspace final : public GalerkinVisibilityWorkspace {
      public:
        Workspace() {}
    };

    class EveryFace final : public GalerkinVisibilityQuery {
      private:
        const GalerkinFaceTable &faces;

      public:
        explicit EveryFace(const GalerkinFaceTable &inFaces) : faces(inFaces) {}

        GalerkinVisibilityWorkspace *newWorkspace() const final { return new Workspace(); }

        int anyFrontFaceHit(
            Ray *ray,
            double minimumDistance,
            double *maximumDistance,
            const GalerkinRayExclusions &exclusions,
            GalerkinVisibilityWorkspace * /*workspace*/) const final
        {
            for ( int i = 0; i < faces.getNumberOfFaces(); i++ ) {
                PlanarFace::RayHit hit;
                if ( !exclusions.excludesFace(i)
                  && faces.getFace(i).rayHit(
                        ray->getOrigin(), ray->getDirection(), true, false, minimumDistance, *maximumDistance, &hit) ) {
                    *maximumDistance = hit.getDistance();
                    return i;
                }
            }
            return -1;
        }
    };

    GalerkinFaceTable faces;
    GalerkinGeometryTable geometries;
    EveryFace visibility;
    java::ArrayList<PatchMesh *> meshes;

    GalerkinTestScene(const GalerkinTestScene &);
    GalerkinTestScene &operator=(const GalerkinTestScene &);

  public:
    GalerkinTestScene() : faces(), geometries(), visibility(faces), meshes() {}

    ~GalerkinTestScene() {
        for ( int i = 0; i < meshes.size(); i++ ) {
            delete meshes.get(i);
        }
    }

    const GalerkinFaceTable &getFaces() const { return faces; }
    GalerkinGeometryTable &getGeometries() { return geometries; }
    const GalerkinVisibilityQuery *getVisibility() const { return &visibility; }
    java::ArrayList<PatchMesh *> &getMeshes() { return meshes; }

    /**
    Adds the parallelogram of a corner and its two edges, whose front side is
    the one of edge1 x edge2. An emittance above zero makes it a light source.
    Returns its face index
    */
    int addRectangle(
        const Vector3Dd &corner,
        const Vector3Dd &edge1,
        const Vector3Dd &edge2,
        double reflectance,
        double emittance)
    {
        const Vector3Dd positions[4] = {corner, corner.add(edge1), corner.add(edge1).add(edge2), corner.add(edge2)};
        return add(PlanarFace(4, positions), reflectance, emittance);
    }

    /** Adds a triangle, counterclockwise seen from its front side */
    int addTriangle(const Vector3Dd &a, const Vector3Dd &b, const Vector3Dd &c, double reflectance, double emittance) {
        const Vector3Dd positions[3] = {a, b, c};
        return add(PlanarFace(3, positions), reflectance, emittance);
    }

    /** A square parallel to z = 0 that faces up, of minimum corner (x, y, z) */
    int addFloor(double x, double y, double z, double side, double reflectance, double emittance) {
        return addRectangle(Vector3Dd(x, y, z), Vector3Dd(side, 0, 0), Vector3Dd(0, side, 0), reflectance, emittance);
    }

    /** A square parallel to z = 0 that faces down, of minimum corner (x, y, z) */
    int addCeiling(double x, double y, double z, double side, double reflectance, double emittance) {
        return addRectangle(Vector3Dd(x, y, z), Vector3Dd(0, side, 0), Vector3Dd(side, 0, 0), reflectance, emittance);
    }

    /** The six faces of the unit cube seen from inside, all alike */
    void addRoom(double reflectance, double emittance) {
        addFloor(0, 0, 0, 1, reflectance, emittance);
        addCeiling(0, 0, 1, 1, reflectance, emittance);
        addRectangle(Vector3Dd(0, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1), reflectance, emittance);
        addRectangle(Vector3Dd(1, 0, 0), Vector3Dd(0, 0, 1), Vector3Dd(0, 1, 0), reflectance, emittance);
        addRectangle(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), Vector3Dd(1, 0, 0), reflectance, emittance);
        addRectangle(Vector3Dd(0, 1, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 0, 1), reflectance, emittance);
    }

    int add(const PlanarFace &face, double reflectance, double emittance) {
        const int index = faces.getNumberOfFaces();
        faces.addFace(
            index, face,
            ColorRgb(reflectance, reflectance, reflectance),
            ColorRgb(emittance, emittance, emittance),
            emittance > 0.0, -1);
        return index;
    }

    /** Adds a primitive node of the kind given with the faces first to last */
    int addPrimitive(GalerkinGeometryNodeKind kind, int first, int last) {
        AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox::empty();
        java::ArrayList<int> items;
        for ( int i = first; i <= last; i++ ) {
            bounds = bounds.enclosing(faces.getBounds(i));
            items.add(i);
        }
        const int node = geometries.addNode(kind, true, bounds, first, last);
        geometries.setItems(node, items);
        return node;
    }

    /** Adds an aggregate of the nodes first to last, whose faces are consecutive */
    int addAggregate(int first, int last) {
        AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox::empty();
        java::ArrayList<int> items;
        for ( int i = first; i <= last; i++ ) {
            bounds = bounds.enclosing(geometries.getBounds(i));
            items.add(i);
        }
        const int node = geometries.addNode(
            GalerkinGeometryNodeKind::AGGREGATE, true, bounds,
            geometries.getFirstFace(first), geometries.getLastFace(last));
        geometries.setItems(node, items);
        return node;
    }

    /**
    Makes the hierarchies: an aggregate of face sets of facesPerSet
    consecutive faces each, root of the clusters and of the scene
    */
    void groupFaces(int facesPerSet) {
        int numberOfSets = 0;
        for ( int first = 0; first < faces.getNumberOfFaces(); first += facesPerSet ) {
            const int end = first + facesPerSet;
            addPrimitive(
                GalerkinGeometryNodeKind::FACE_SET, first,
                (end < faces.getNumberOfFaces() ? end : faces.getNumberOfFaces()) - 1);
            numberOfSets++;
        }
        const int root = addAggregate(0, numberOfSets - 1);
        geometries.setClusterRoot(root);
        geometries.addToSceneWorld(root);
    }

    /** Makes the triangle mesh of every face; the emitters are of material 1, the others of material 0 */
    void buildMeshes() {
        int nextElementId = 0;
        for ( int i = 0; i < faces.getNumberOfFaces(); i++ ) {
            meshes.add(new PatchMesh(faces, i, faces.isLightSource(i) ? 1 : 0, i, &nextElementId));
        }
    }

    /** Gives the scene to a solver */
    void bind(GalerkinSolver *solver) {
        solver->setFaces(&faces);
        solver->setGeometries(&geometries);
        solver->setRadiometry(GalerkinRadiometry::fromFaces(faces));
        solver->setVisibility(&visibility, nullptr);
    }
};

#endif
