#ifndef __ACOUSTIC_SPACE__
#define __ACOUSTIC_SPACE__

#include "vsdk/toolkit/environment/acoustics/AcousticCellKind.h"
#include "vsdk/toolkit/environment/acoustics/AcousticPolygon.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafMatrix.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinks.h"

/**
The space of a building, divided in convex cells by the polygons that the sound
finds: the cells with what is in each one, and the links between them. Its
unit is the meter.

A wall, and a piece of furniture, have cells of their own: what goes
through one of them enters by one link and goes out by another.
It does not change after it is made.
*/
class AcousticSpace final {
  private:
    /// OWN: deleted in `AcousticSpace::~AcousticSpace`.
    BinarySpacePartitionSubdivision *subdivision;
    BinarySpacePartitionLinks links;
    java::ArrayList<AcousticPolygon> polygons;
    java::ArrayList<AcousticCellKind> kinds;
    bool wholeWalls;

  public:
    /**
    @param links of the same subdivision and polygons
    @param kinds one for each leaf
    @param wholeWalls whether the walls have their two sides. Without the outer one, a cell behind
    a wall can have the wall and what is after it
    */
    /// OWN: `subdivision`: ownership passes to this object; deleted in the destructor.
    AcousticSpace(BinarySpacePartitionSubdivision *subdivision, const BinarySpacePartitionLinks &links,
        const java::ArrayList<AcousticPolygon> &polygons, const java::ArrayList<AcousticCellKind> &kinds,
        bool wholeWalls):
        subdivision(subdivision), links(links), polygons(polygons), kinds(kinds), wholeWalls(wholeWalls) {}
    AcousticSpace(const AcousticSpace &other) = delete;
    AcousticSpace &operator=(const AcousticSpace &other) = delete;
    ~AcousticSpace() { delete subdivision; }

    const BinarySpacePartitionSubdivision &getSubdivision() const { return *subdivision; }
    const BinarySpacePartitionLinks &getLinks() const { return links; }
    int getPolygonCount() const { return (int)polygons.size(); }
    const AcousticPolygon &getPolygon(int index) const { return polygons.get(index); }
    bool hasWholeWalls() const { return wholeWalls; }

    int getCellCount() const { return (int)kinds.size(); }
    AcousticCellKind getKind(int cell) const { return kinds.get(cell); }
    /** The sound goes through it only by transmission */
    bool isSolid(int cell) const {
        return kinds.get(cell) == AcousticCellKind::WALL || kinds.get(cell) == AcousticCellKind::FURNITURE;
    }
    /** @throws IllegalArgumentException if the point is out of the domain */
    int findCell(const Vector3Dd &point) const;

    /** The indices of the links that no polygon covers, between two cells with air */
    java::ArrayList<int> listAirWays() const;
    /** The cells with air that a straight line in the air can join, as `BinarySpacePartitionReachability` */
    BinarySpacePartitionLeafMatrix findDirectReach() const;
};

#endif
