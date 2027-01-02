#include "jackson/databind/ObjectMapper.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/io/acoustics/AcousticSpaceReader.h"

using jackson::databind::JsonNode;

const char *const AcousticSpaceReader::VERSION = "1";

AcousticSpace *
AcousticSpaceReader::read(java::InputStream *inputRef)
{
    jackson::databind::ObjectMapper mapper;
    const JsonNode root = mapper.readTree(inputRef);
    if ( !root.isObject() ) {
        throw java::IOException(java::String("It is not a divided space. ").concat(mapper.getReadProblem()));
    }
    if ( !root.path("version").asText().equals(VERSION) ) {
        throw java::IOException(java::String::format("The divided space is of the version '%s', and not '%s'",
            root.path("version").asText().c_str(), VERSION));
    }
    if ( !root.path("settings").path("walls").isBoolean() ) {
        throw java::IOException("The divided space does not say if it has whole walls");
    }
    const java::ArrayList<AcousticPolygon> polygons = readPolygons(root);
    const java::ArrayList<AcousticCellKind> kinds = readKinds(root);
    java::ArrayList<java::ArrayList<Vector3Dd>> corners;
    for ( int i = 0; i < polygons.size(); i++ ) {
        corners.add(polygons.get(i).getCorners());
    }
    /// OWN: handed to the new `AcousticSpace`; deleted here if the links cannot be made.
    BinarySpacePartitionSubdivision *subdivision = readSubdivision(root);
    try {
        const BinarySpacePartitionLinks links = BinarySpacePartitionLinks::ofSubdivision(*subdivision, corners);
        return new AcousticSpace(subdivision, links, polygons, kinds, root.path("settings").path("walls").asBoolean());
    }
    catch ( java::IllegalArgumentException &e ) {
        delete subdivision;
        throw java::IOException(e.getMessage());
    }
}

BinarySpacePartitionSubdivision *
AcousticSpaceReader::readSubdivision(const JsonNode &root)
{
    const double tolerance = readNumber(root.path("tolerance"));
    const JsonNode &leaves = readList(root, "leaves");
    const JsonNode &polygons = readList(root, "polygons");
    java::ArrayList<int> polygonPlanes;
    for ( long i = 0; i < polygons.size(); i++ ) {
        polygonPlanes.add(readIndex(polygons.path(i).path("plane"), readList(root, "planes").size()));
    }
    java::ArrayList<java::ArrayList<int>> leafPolygons;
    for ( long i = 0; i < leaves.size(); i++ ) {
        const JsonNode &list = readList(leaves.path(i), "polygons");
        java::ArrayList<int> indices;
        for ( long j = 0; j < list.size(); j++ ) {
            indices.add(readIndex(list.path(j), polygons.size()));
        }
        leafPolygons.add(indices);
    }
    /// OWN: handed to the new subdivision; deleted here if it is not valid.
    BinarySpacePartitionTree *tree = new BinarySpacePartitionTree();
    try {
        readTree(root, tree);
        tree->finish();
    }
    catch ( java::IllegalArgumentException &e ) {
        delete tree;
        throw java::IOException(e.getMessage());
    }
    catch ( java::IOException & ) {
        delete tree;
        throw;
    }
    return new BinarySpacePartitionSubdivision(tree, tolerance, polygonPlanes, leafPolygons);
}

void
AcousticSpaceReader::readTree(const JsonNode &root, BinarySpacePartitionTree *treeRef)
{
    const JsonNode &planes = readList(root, "planes");
    const JsonNode &nodes = readList(root, "nodes");
    const JsonNode &leaves = readList(root, "leaves");
    for ( long i = 0; i < planes.size(); i++ ) {
        const JsonNode &plane = planes.path(i);
        treeRef->addPlane(InfinitePlane(readNumber(plane.path(0L)), readNumber(plane.path(1)),
            readNumber(plane.path(2)), readNumber(plane.path(3))));
    }
    // The box of a node encloses the ones of its children, which are after it
    java::ArrayList<AxisAlignedBoundingBox> boxes;
    for ( long i = 0; i < nodes.size(); i++ ) {
        boxes.add(AxisAlignedBoundingBox::empty());
    }
    for ( int i = (int)nodes.size() - 1; i > 0; i-- ) {
        boxes.set(i, readChildBox(root, i, nodes.path(i).path(1).asInt(), boxes).enclosing(
            readChildBox(root, i, nodes.path(i).path(2).asInt(), boxes)));
    }
    if ( nodes.size() > 0 ) {
        boxes.set(0, readBox(root.path("domain")));
    }
    for ( int i = 0; i < nodes.size(); i++ ) {
        BinarySpacePartitionElement children[2];
        for ( int side = 0; side < 2; side++ ) {
            const int code = nodes.path(i).path(side + 1).asInt();
            children[side] = code >= 0 ? BinarySpacePartitionElement::ofNode(code) :
                BinarySpacePartitionElement::ofLeaf(-1 - code);
        }
        treeRef->addNode(readIndex(nodes.path(i).path(0L), planes.size()), children[0], children[1], boxes.get(i));
    }
    for ( long i = 0; i < leaves.size(); i++ ) {
        treeRef->addLeaf(readBox(leaves.path(i).path("bounds")));
    }
}

AxisAlignedBoundingBox
AcousticSpaceReader::readChildBox(const JsonNode &root, int node, int code,
    const java::ArrayList<AxisAlignedBoundingBox> &boxes)
{
    if ( code < 0 ) {
        return readBox(root.path("leaves").path(-1L - code).path("bounds"));
    }
    if ( code <= node || code >= boxes.size() ) {
        throw java::IOException(java::String::format("The node %d has a child that is not after it", node));
    }
    return boxes.get(code);
}

java::ArrayList<AcousticPolygon>
AcousticSpaceReader::readPolygons(const JsonNode &root)
{
    const JsonNode &list = readList(root, "polygons");
    java::ArrayList<AcousticPolygon> polygons;
    for ( long i = 0; i < list.size(); i++ ) {
        const JsonNode &corners = readList(list.path(i), "corners");
        if ( corners.size() < 3 || !list.path(i).path("acoustic").isString() ) {
            throw java::IOException(java::String::format("The polygon %ld has no area or no material", i));
        }
        java::ArrayList<Vector3Dd> points;
        for ( long j = 0; j < corners.size(); j++ ) {
            points.add(Vector3Dd(readNumber(corners.path(j).path(0L)), readNumber(corners.path(j).path(1)),
                readNumber(corners.path(j).path(2))));
        }
        polygons.add(AcousticPolygon(points, list.path(i).path("acoustic").asText()));
    }
    return polygons;
}

java::ArrayList<AcousticCellKind>
AcousticSpaceReader::readKinds(const JsonNode &root)
{
    const JsonNode &leaves = readList(root, "leaves");
    java::ArrayList<AcousticCellKind> kinds;
    for ( long i = 0; i < leaves.size(); i++ ) {
        const java::String name = leaves.path(i).path("kind").asText();
        if ( name.equals("air") ) {
            kinds.add(AcousticCellKind::AIR);
        }
        else if ( name.equals("wall") ) {
            kinds.add(AcousticCellKind::WALL);
        }
        else if ( name.equals("furniture") ) {
            kinds.add(AcousticCellKind::FURNITURE);
        }
        else if ( name.equals("outside") ) {
            kinds.add(AcousticCellKind::OUTSIDE);
        }
        else {
            throw java::IOException(java::String::format("The cell %ld is of the unknown kind '%s'", i, name.c_str()));
        }
    }
    return kinds;
}

AxisAlignedBoundingBox
AcousticSpaceReader::readBox(const JsonNode &node)
{
    return AxisAlignedBoundingBox(
        Vector3Dd(readNumber(node.path(0L)), readNumber(node.path(1)), readNumber(node.path(2))),
        Vector3Dd(readNumber(node.path(3)), readNumber(node.path(4)), readNumber(node.path(5))));
}

double
AcousticSpaceReader::readNumber(const JsonNode &node)
{
    if ( !node.isNumber() ) {
        throw java::IOException("The divided space does not have one of its numbers");
    }
    return node.asDouble();
}

int
AcousticSpaceReader::readIndex(const JsonNode &node, long count)
{
    if ( !node.isIntegralNumber() || node.asInt() < 0 || node.asInt() >= count ) {
        throw java::IOException(java::String::format("The divided space names '%s' in a list of %ld",
            node.asText().c_str(), count));
    }
    return node.asInt();
}

const JsonNode &
AcousticSpaceReader::readList(const JsonNode &parent, const java::String &name)
{
    if ( !parent.path(name).isArray() ) {
        throw java::IOException(java::String::format("The divided space has no list '%s'", name.c_str()));
    }
    return parent.path(name);
}
