//= References:                                                             =
//= [FUNK1998] Funkhouser, T.; Carlbom, I.; Elko, G.; Pingali, G.;        =
//=          Sondhi, M.; West, J. "A Beam Tracing Approach to Acoustic    =
//=          Modeling for Interactive Virtual Environments", SIGGRAPH     =
//=          1998.                                                        =

#ifndef __BINARY_SPACE_PARTITION_LINKS__
#define __BINARY_SPACE_PARTITION_LINKS__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLink.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSubdivision.h"

/**
The links between the leaves of a `BinarySpacePartitionTree`: the cell
adjacency graph of [FUNK1998]. The leaves are its nodes, and two of them are
neighbors by each part of the boundary that they share.

The part of the plane of a node that is in its cell goes down its two
subtrees, and what arrives to a leaf at each side is a link. With the polygons
of a `BinarySpacePartitionSubdivision`, each link is divided where a polygon
covers only a part of it. The sides of the domain are not links.

What a link does to who crosses it is data of the program, by its index or by
the ones of its polygons. It does not change after it is made.
*/
class BinarySpacePartitionLinks final {
  private:
    java::ArrayList<BinarySpacePartitionLink> links;
    java::ArrayList<java::ArrayList<int>> leafLinks;

    BinarySpacePartitionLinks(const java::ArrayList<BinarySpacePartitionLink> &links, int leafCount);

    static void checkLeaves(const BinarySpacePartitionTree &tree);
    static void addLinks(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &element,
        const BinarySpacePartitionCell &cell, double tolerance, java::ArrayList<BinarySpacePartitionLink> &links);
    static void addPieces(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &element,
        const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &inside, double tolerance,
        java::ArrayList<java::ArrayList<Vector3Dd>> &pieces, java::ArrayList<int> &leaves);
    static bool isOnPlane(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal, double distance,
        double tolerance);
    static void addParts(const BinarySpacePartitionLink &link, const BinarySpacePartitionSubdivision &subdivision,
        const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons,
        java::ArrayList<BinarySpacePartitionLink> &links);
    static void divide(const BinarySpacePartitionLink &link, int polygon,
        const java::ArrayList<Vector3Dd> &outline, const Vector3Dd &normal, double tolerance,
        java::ArrayList<BinarySpacePartitionLink> &parts);
    static BinarySpacePartitionLink withCorners(const BinarySpacePartitionLink &link,
        const java::ArrayList<Vector3Dd> &corners, const java::ArrayList<int> &polygons);

  public:
    /**
    The links of the first tree, all of them open
    @param tolerance of the cells, as in `BinarySpacePartitionCell`
    @throws IllegalArgumentException if the tolerance is not positive, or if several nodes share a leaf: it
    is not a convex cell, and a link has to know which part is at its side
    */
    static BinarySpacePartitionLinks ofTree(const BinarySpacePartitionTree &tree, double tolerance);
    /**
    The links of a subdivision, each one open or covered
    @param polygons the ones that its builder received
    @throws IllegalArgumentException if their number is not the one of the subdivision, and as `ofTree`
    */
    static BinarySpacePartitionLinks ofSubdivision(const BinarySpacePartitionSubdivision &subdivision,
        const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons);

    int getLinkCount() const { return (int)links.size(); }
    const BinarySpacePartitionLink &getLink(int index) const { return links.get(index); }
    /** The links of a leaf, from the lowest index */
    const java::ArrayList<int> &getLinksOf(int leaf) const { return leafLinks.get(leaf); }
    /** The links that no polygon covers */
    int getOpenLinkCount() const;
};

#endif
