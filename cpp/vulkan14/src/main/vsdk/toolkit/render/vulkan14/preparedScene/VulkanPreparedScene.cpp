#include <cstdio>
#include <typeinfo>

#include "java/lang/Double.h"
#include "java/lang/Exception.h"
#include "java/lang/Integer.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Volume.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgMembershipRule.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRegionGrid.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanBodyIndex.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPackers.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPreparedScene.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolyhedralSolidPacker.h"

VulkanPreparedScene::VulkanPreparedScene() :
    polygonalApproximation(false), signedDistances(false), numberOfBodies(0), maximumCsgLeaves(0)
{
}

void
VulkanPreparedScene::setPolygonalApproximation(bool value)
{
    polygonalApproximation = value;
}

void
VulkanPreparedScene::setSignedDistances(bool value)
{
    signedDistances = value;
}

const java::ArrayList<java::String> &
VulkanPreparedScene::getApproximatedBodies() const
{
    return approximatedBodies;
}

/** Whether the geometry has an interior for the constructive solids of the
CPU, which are the ones to reproduce */
bool
VulkanPreparedScene::isSolid(const Geometry &geometry)
{
    const Ray ray(Vector3Dd(0.0, 0.0, 0.0), Vector3Dd(0.0, 0.0, 1.0));
    RaySolidClassification classification;
    return geometry.classifyRay(ray, RayCrossingQuery(0.0, java::Double::MAX_VALUE), classification) !=
        RaySolidQueryStatus::Unsupported;
}

/** @return the record of the polygons of a finite solid, or -1 */
int
VulkanPreparedScene::packAsPolygons(const Geometry &geometry)
{
    Volume *volume = const_cast<Volume *>(dynamic_cast<const Volume *>(&geometry));
    if (volume == nullptr || dynamic_cast<const PolyhedralBoundedSolid *>(volume) != nullptr ||
        dynamic_cast<const PlanarHalfSpace *>(volume) != nullptr) {
        return -1;
    }
    if (dynamic_cast<const QuadricSurface *>(volume) != nullptr) {
        GeometryBounds bounds;
        volume->getBounds(bounds);
        if (bounds.getKind() != GeometryBounds::Kind::Finite) {
            return -1;
        }
    }
    PolyhedralBoundedSolid *solid = nullptr;
    try {
        solid = volume->exportToPolyhedralBoundedSolid();
    }
    catch (const java::Exception &e) {
        fprintf(stderr, "A solid has no polygons: %s\n", e.getMessage().c_str());
    }
    if (solid == nullptr) {
        return -1;
    }
    const int record = static_cast<int>(tables.getGeometries().size());
    const bool isPacked = VulkanPolyhedralSolidPacker(false).pack(*solid, tables);
    delete solid;
    return isPacked ? record : -1;
}

int
VulkanPreparedScene::packGeometry(const Geometry &geometry, bool isPolygonalAllowed)
{
    if (signedDistances) {
        return VulkanGeometryPackers::packSignedDistance(geometry, tables);
    }
    int record = -1;
    if (isPolygonalAllowed && polygonalApproximation) {
        record = packAsPolygons(geometry);
    }
    if (record < 0) {
        record = VulkanGeometryPackers::pack(geometry, tables);
    }
    if (record < 0 && isPolygonalAllowed) {
        record = packAsPolygons(geometry);
        if (record >= 0) {
            approximatedBodies.add(typeid(geometry).name());
        }
    }
    return record;
}

bool
VulkanPreparedScene::addPlacedGeometry(const SimpleBody &body, int appearance,
    bool isPolygonalAllowed, VulkanBodyRecord &outRecord)
{
    const Geometry *geometry = body.getGeometry();
    Matrix4x4d forward;
    Matrix4x4d inverse;
    if (geometry == nullptr ||
        body.queryAffinePlacement(forward, inverse) != AffinePlacementStatus::Valid) {
        return false;
    }
    int record;
    java::HashMap<const Geometry *, int> &records =
        isPolygonalAllowed ? geometryRecords : leafRecords;
    if (records.containsKey(geometry)) {
        record = *records.get(geometry);
    }
    else {
        record = packGeometry(*geometry, isPolygonalAllowed);
        records.put(geometry, record);
    }
    if (record < 0) {
        return false;
    }
    outRecord.geometry = record;
    outRecord.csg = -1;
    outRecord.placement = tables.addPlacement(forward, inverse);
    if (signedDistances) {
        tables.addNumber(body.getSignedDistanceScale());
        tables.addNumber(body.isSignedDistanceConvex() ? 1.0 : 0.0);
    }
    outRecord.appearance = appearance;
    return true;
}

double
VulkanPreparedScene::largestCoordinate(const Vector3Dd &point)
{
    return java::Math::max(java::Math::abs(point.x()),
        java::Math::max(java::Math::abs(point.y()), java::Math::abs(point.z())));
}

/** The numbers of a body of the scene that `bodyDistance.glsl` documents,
after those of its placement: these have to be the last ones of the table */
void
VulkanPreparedScene::addDistanceData(const SimpleBody &body)
{
    Matrix4x4d forward;
    Matrix4x4d inverse;
    body.queryAffinePlacement(forward, inverse);
    const Vector3Dd origin(0.0, 0.0, 0.0);
    double reach = largestCoordinate(forward.multiply(origin));
    const CsgBody *csg = dynamic_cast<const CsgBody *>(&body);
    for (long int i = 0; csg != nullptr && i < csg->getLeafCount(); i++) {
        Matrix4x4d leafForward;
        csg->getLeaf(i)->queryAffinePlacement(leafForward, inverse);
        reach = java::Math::max(reach, largestCoordinate(forward.multiply(leafForward.multiply(origin))));
    }
    tables.addNumber(reach);

    GeometryBounds bounds;
    body.getWorldBounds(bounds);
    const bool isFinite = bounds.getKind() == GeometryBounds::Kind::Finite;
    tables.addVector(isFinite ? bounds.getMinimum() : origin);
    tables.addVector(isFinite ? bounds.getMaximum() : origin);
    tables.addNumber(isFinite ? BOX_FINITE :
        bounds.getKind() == GeometryBounds::Kind::Empty ? BOX_EMPTY : BOX_NONE);
}

int
VulkanPreparedScene::addRegionGrid(const CsgBody &body)
{
    const CsgRegionGrid *grid = body.getRegionGrid();
    if (grid == nullptr) {
        return -1;
    }
    const java::ArrayList<int> &codes = grid->getCodes();
    const java::ArrayList<int> &cells = grid->getCells();
    const java::ArrayList<double> &constants = grid->getConstants();

    const Vector3Dd minimum = grid->getMinimum();
    const int numbersPlace = tables.addNumber(minimum.x());
    tables.addNumber(minimum.y());
    tables.addNumber(minimum.z());
    tables.addNumber(grid->getCellSize());
    tables.addNumber(grid->getCellRadius());
    for (long int i = 0; i < constants.size(); i++) {
        tables.addNumber(constants.get(i));
    }

    const int codesPlace = static_cast<int>(tables.getIntegers().size());
    for (long int i = 0; i < codes.size(); i++) {
        tables.addInteger(codes.get(i));
    }
    const int record = tables.addInteger(grid->getSize(0));
    tables.addInteger(grid->getSize(1));
    tables.addInteger(grid->getSize(2));
    tables.addInteger(numbersPlace);
    tables.addInteger(codesPlace);
    tables.addInteger(grid->isConvex() ? 1 : 0);
    for (long int i = 0; i < cells.size(); i++) {
        tables.addInteger(cells.get(i));
    }
    return record;
}

int
VulkanPreparedScene::countLeaves(const CsgExpression &expression)
{
    int leaves = 0;
    for (long int i = 0; i < expression.getOperandCount(); i++) {
        const CsgExpression *child = expression.getOperand(i)->getChildExpression();
        leaves += child != nullptr ? countLeaves(*child) : 1;
    }
    return leaves;
}

void
VulkanPreparedScene::collectLeaves(
    const CsgExpression &expression, const CsgBody &body, java::ArrayList<int> &outOrder)
{
    for (long int i = 0; i < expression.getOperandCount(); i++) {
        const CsgOperandView *operand = expression.getOperand(i);
        if (operand->getChildExpression() != nullptr) {
            collectLeaves(*operand->getChildExpression(), body, outOrder);
            continue;
        }
        for (long int leaf = 0; leaf < body.getLeafCount(); leaf++) {
            // Equal leaves may have different materials: each is taken once
            const int index = static_cast<int>(leaf);
            if (!outOrder.contains(index) &&
                CsgBodyOperand(*body.getLeaf(leaf)).isSameSolid(*operand)) {
                outOrder.add(index);
                break;
            }
        }
    }
}

bool
VulkanPreparedScene::compile(const CsgExpression &expression, int depth, int &leaf,
    java::ArrayList<int> &outCode)
{
    const CsgOperation operation = expression.getOperation();
    const int code = operation == CsgOperation::UNION ? CSG_UNION :
        operation == CsgOperation::INTERSECTION ? CSG_INTERSECTION : CSG_DIFFERENCE;
    for (long int i = 0; i < expression.getOperandCount(); i++) {
        const int operandDepth = i == 0 ? depth : depth + 1;
        if (operandDepth >= MAXIMUM_CSG_DEPTH) {
            return false;
        }
        const CsgExpression *child = expression.getOperand(i)->getChildExpression();
        if (child == nullptr) {
            outCode.add(leaf++);
        }
        else if (!compile(*child, operandDepth, leaf, outCode)) {
            return false;
        }
        if (i > 0) {
            outCode.add(code);
        }
    }
    return true;
}

void
VulkanPreparedScene::addLeafData(const CsgExpression &expression, int leafTable, bool reversed,
    const java::ArrayList<int> &conditions, int &leaf)
{
    const CsgOperation operation = expression.getOperation();
    const long int count = expression.getOperandCount();

    // Membership code of each operand, with the leaf numbers of the body
    java::ArrayList<int> codePlaces;
    java::ArrayList<int> codeSizes;
    int numbered = leaf;
    for (long int i = 0; i < count; i++) {
        java::ArrayList<int> code;
        const CsgExpression *child = expression.getOperand(i)->getChildExpression();
        if (child != nullptr) {
            compile(*child, 0, numbered, code);
        }
        else {
            code.add(numbered++);
        }
        codePlaces.add(static_cast<int>(tables.getIntegers().size()));
        codeSizes.add(static_cast<int>(code.size()));
        for (long int k = 0; k < code.size(); k++) {
            tables.addInteger(code.get(k));
        }
    }

    for (long int i = 0; i < count; i++) {
        // Innermost first: the order in which the CPU filters the events
        java::ArrayList<int> own;
        for (long int j = 0; j < count && CsgMembershipRule::filtersEvents(operation); j++) {
            if (j == i) {
                continue;
            }
            const bool single = expression.getOperand(j)->getChildExpression() == nullptr;
            own.add((CsgMembershipRule::requiresContainment(operation, i, j) ? CSG_MUST_CONTAIN : 0) |
                (single ? CSG_SINGLE_LEAF : 0));
            own.add(codePlaces.get(j));
            own.add(codeSizes.get(j));
        }
        for (long int k = 0; k < conditions.size(); k++) {
            own.add(conditions.get(k));
        }
        const bool operandReversed =
            operation == CsgOperation::DIFFERENCE && i > 0 ? !reversed : reversed;
        const CsgExpression *child = expression.getOperand(i)->getChildExpression();
        if (child != nullptr) {
            addLeafData(*child, leafTable, operandReversed, own, leaf);
            continue;
        }
        const int data = leafTable + CSG_LEAF_SIZE * leaf++;
        tables.setInteger(data, operandReversed ? 1 : 0);
        tables.setInteger(data + 1, static_cast<int>(tables.getIntegers().size()));
        tables.setInteger(data + 2, static_cast<int>(own.size() / CSG_CONDITION_SIZE));
        for (long int k = 0; k < own.size(); k++) {
            tables.addInteger(own.get(k));
        }
    }
}

bool
VulkanPreparedScene::addCsgBody(
    const CsgBody &body, int firstAppearance, VulkanBodyRecord &outRecord)
{
    const CsgExpression &expression = body.getExpression();
    const int leafCount = static_cast<int>(body.getLeafCount());
    java::ArrayList<int> code;
    int numbered = 0;
    Matrix4x4d forward;
    Matrix4x4d inverse;
    if (leafCount == 0 || countLeaves(expression) != leafCount ||
        !compile(expression, 0, numbered, code) ||
        body.queryAffinePlacement(forward, inverse) != AffinePlacementStatus::Valid) {
        return false;
    }
    java::ArrayList<int> leafOrder;
    collectLeaves(expression, body, leafOrder);
    if (leafOrder.size() != leafCount) {
        return false;
    }

    java::ArrayList<VulkanBodyRecord> leaves;
    for (int i = 0; i < leafCount; i++) {
        const int leafIndex = leafOrder.get(i);
        const SimpleBody *leaf = body.getLeaf(leafIndex);
        VulkanBodyRecord record;
        if (leaf->getGeometry() == nullptr || (!signedDistances && !isSolid(*leaf->getGeometry())) ||
            !addPlacedGeometry(*leaf, firstAppearance + 1 + leafIndex, false, record)) {
            return false;
        }
        leaves.add(record);
    }
    const int firstLeaf = static_cast<int>(tables.getBodies().size());
    for (int i = 0; i < leafCount; i++) {
        tables.addBody(leaves.get(i));
    }

    const int csg = tables.addInteger(static_cast<int>(body.getEvaluator()));
    tables.addInteger(leafCount);
    tables.addInteger(firstLeaf);
    const int codePlace = csg + CSG_HEADER_SIZE + CSG_LEAF_SIZE * leafCount;
    tables.addInteger(codePlace);
    tables.addInteger(static_cast<int>(code.size()));
    tables.addInteger(-1);
    for (int i = 0; i < CSG_LEAF_SIZE * leafCount; i++) {
        tables.addInteger(0);
    }
    for (long int i = 0; i < code.size(); i++) {
        tables.addInteger(code.get(i));
    }
    int leaf = 0;
    addLeafData(expression, csg + CSG_HEADER_SIZE, false, java::ArrayList<int>(), leaf);

    if (signedDistances) {
        const int regions = addRegionGrid(body);
        tables.setInteger(csg + CSG_HEADER_SIZE - 1, regions);
    }

    outRecord.geometry = -1;
    outRecord.csg = csg;
    outRecord.placement = tables.addPlacement(forward, inverse);
    if (signedDistances) {
        tables.addNumber(body.getSignedDistanceScale());
        tables.addNumber(body.isSignedDistanceConvex() ? 1.0 : 0.0);
    }
    outRecord.appearance = firstAppearance;
    maximumCsgLeaves = leafCount > maximumCsgLeaves ? leafCount : maximumCsgLeaves;
    return true;
}

void
VulkanPreparedScene::addIndex(
    const PreparedSimpleScene &scene, const java::ArrayList<int> &supported)
{
    const PreparedScene &prepared = scene.getScene();
    VulkanBodyIndex index;
    for (long int i = 0; i < supported.size(); i++) {
        const int body = supported.get(i);
        if (prepared.isBounded(body)) {
            index.addBounded(body, prepared.getBounds(body));
        }
        else {
            index.addUnbounded(body);
        }
    }
    index.write(tables, numberOfBodies);
}

void
VulkanPreparedScene::build(const PreparedSimpleScene &scene)
{
    tables.clear();
    geometryRecords.clear();
    leafRecords.clear();
    unsupportedBodies.clear();
    approximatedBodies.clear();
    maximumCsgLeaves = 0;
    numberOfBodies = scene.getNumberOfBodies();
    for (int i = 0; i < VulkanBodyIndex::HEADER_SIZE; i++) {
        tables.addInteger(0);
    }

    VulkanBodyRecord missing;
    missing.geometry = -1;
    missing.csg = -1;
    missing.placement = 0;
    missing.appearance = 0;
    for (int i = 0; i < numberOfBodies; i++) {
        tables.addBody(missing);
    }
    java::ArrayList<int> supported;
    for (int i = 0; i < numberOfBodies; i++) {
        const SimpleBody *body = scene.getBody(i);
        const CsgBody *csg = dynamic_cast<const CsgBody *>(body);
        const int appearance = scene.getScene().getFirstMaterialIndex(i);
        VulkanBodyRecord record = missing;
        const bool isWanted = !signedDistances ||
            body->getSignedDistanceQuality() != SignedDistanceQuality::Unsupported;
        const bool isSupported = isWanted && (csg != nullptr ?
            addCsgBody(*csg, appearance, record) : addPlacedGeometry(*body, appearance, true, record));
        if (!isSupported) {
            const Geometry *geometry = body->getGeometry();
            unsupportedBodies.add(java::String("body ") + java::String::valueOf(i) + ": " +
                (csg != nullptr ? "constructive solid" :
                    geometry != nullptr ? typeid(*geometry).name() : "no geometry"));
            continue;
        }
        if (signedDistances) {
            addDistanceData(*body);
        }
        tables.setBody(i, record);
        supported.add(i);
    }
    addIndex(scene, supported);
}

const VulkanGeometryTables &
VulkanPreparedScene::getTables() const
{
    return tables;
}

int
VulkanPreparedScene::getNumberOfBodies() const
{
    return numberOfBodies;
}

int
VulkanPreparedScene::getMaximumCsgLeaves() const
{
    return maximumCsgLeaves;
}

int
VulkanPreparedScene::getCsgBodies() const
{
    return maximumCsgLeaves == 0 ? 0 : maximumCsgLeaves <= USUAL_CSG_LEAVES ? 1 : 2;
}

const java::ArrayList<java::String> &
VulkanPreparedScene::getUnsupportedBodies() const
{
    return unsupportedBodies;
}

int
VulkanPreparedScene::getGeometryRecord(const Geometry &geometry) const
{
    const int *record = geometryRecords.get(&geometry);
    return record != nullptr ? *record : -1;
}
