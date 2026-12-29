#ifndef __VULKAN_PREPARED_SCENE__
#define __VULKAN_PREPARED_SCENE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"

class CsgBody;
class CsgExpression;
class Geometry;
class PreparedSimpleScene;
class SimpleBody;
class Vector3Dd;

/**
A `PreparedSimpleScene` as the tables of the GLSL geometry modules: body i is
the record i of the bodies, followed by the records of the leaves of the CSG
bodies. Material indices are copied without looking at them.

The order of integers[] that `sceneTraversal.glsl` and `body.glsl` read is
documented there.

A body with a geometry that no module traces is left out of the scene and
reported (`getUnsupportedBodies`): the caller decides what to do.
*/
class VulkanPreparedScene {
  private:
    static const int CSG_HEADER_SIZE = 6;
    static const int CSG_LEAF_SIZE = 3;
    static const int CSG_CONDITION_SIZE = 3;
    static const int CSG_MUST_CONTAIN = 1;
    static const int CSG_SINGLE_LEAF = 2;
    static const int CSG_UNION = -1;
    static const int CSG_INTERSECTION = -2;
    static const int CSG_DIFFERENCE = -3;
    // Limits of `body.glsl`
    static const int USUAL_CSG_LEAVES = 32;
    static const int MAXIMUM_CSG_DEPTH = 32;
    // Boxes of `bodyDistance.glsl`
    static const int BOX_FINITE = 0;
    static const int BOX_EMPTY = 1;
    static const int BOX_NONE = 2;

    VulkanGeometryTables tables;
    java::HashMap<const Geometry *, int> geometryRecords;
    // Of the leaves of the CSG bodies, which are never polygons
    java::HashMap<const Geometry *, int> leafRecords;
    java::ArrayList<java::String> unsupportedBodies;
    java::ArrayList<java::String> approximatedBodies;
    bool polygonalApproximation;
    bool signedDistances;
    int numberOfBodies;
    int maximumCsgLeaves;

    bool addPlacedGeometry(const SimpleBody &body, int appearance, bool isPolygonalAllowed,
        VulkanBodyRecord &outRecord);
    int packGeometry(const Geometry &geometry, bool isPolygonalAllowed);
    int packAsPolygons(const Geometry &geometry);
    static bool isSolid(const Geometry &geometry);
    static double largestCoordinate(const Vector3Dd &point);
    void addDistanceData(const SimpleBody &body);
    bool addCsgBody(const CsgBody &body, int firstAppearance, VulkanBodyRecord &outRecord);
    /** The regions of a constructive solid, as `bodyDistance.glsl` documents them; -1 without them */
    int addRegionGrid(const CsgBody &body);
    static int countLeaves(const CsgExpression &expression);
    /** Index in the body of each leaf, in the order of the expression */
    static void collectLeaves(const CsgExpression &expression, const CsgBody &body,
        java::ArrayList<int> &outOrder);
    /** Postfix code of the leaves, numbered from `leaf` on */
    static bool compile(const CsgExpression &expression, int depth, int &leaf,
        java::ArrayList<int> &outCode);
    /**
    Orientation and conditions of the leaves below an expression.
    @param conditions the ones of the expression itself, three values each
    */
    void addLeafData(const CsgExpression &expression, int leafTable, bool reversed,
        const java::ArrayList<int> &conditions, int &leaf);
    void addIndex(const PreparedSimpleScene &scene, const java::ArrayList<int> &supported);

  public:
    VulkanPreparedScene();

    /**
    Selects the polygons of `Volume::exportToPolyhedralBoundedSolid`, for the
    next scenes, instead of the surfaces of the solids that have that export
    (see `RendererConfiguration::setUsePolygonalApproximationOnGpu`). The
    leaves of a constructive solid and the infinite solids always are
    their own surfaces.
    */
    void setPolygonalApproximation(bool value);

    /**
    Selects, for the next scenes, the tables of the raymarching of
    `etc/vulkanShaders/sdf` instead of those of the ray intersections. The
    bodies without a signed distance, or whose distance was not prepared
    (`Geometry::prepareSignedDistance`), are left out and reported.
    */
    void setSignedDistances(bool value);

    /** Replaces the tables with those of a scene */
    void build(const PreparedSimpleScene &scene);

    const VulkanGeometryTables &getTables() const;
    int getNumberOfBodies() const;
    /** @return the leaves of the largest CSG body, or 0 without them */
    int getMaximumCsgLeaves() const;
    /** Value of the constant CSG_BODIES of `body.glsl` that the scene needs */
    int getCsgBodies() const;
    /** One line for each body that is not in the tables */
    const java::ArrayList<java::String> &getUnsupportedBodies() const;
    /** One line for each body traced as polygons because no module traces it,
    without having asked for polygons */
    const java::ArrayList<java::String> &getApproximatedBodies() const;
    /** @return the record of a geometry of the scene, or -1 */
    int getGeometryRecord(const Geometry &geometry) const;
};

#endif
