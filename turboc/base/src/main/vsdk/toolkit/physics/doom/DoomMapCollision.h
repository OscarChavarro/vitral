#ifndef __VSDK_DOOM_MAP_COLLISION__
#define __VSDK_DOOM_MAP_COLLISION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomDirectedLine.h"
#include "vsdk/toolkit/physics/doom/DoomBody.h"
#include "vsdk/toolkit/physics/doom/DoomPlacement.h"
#include "vsdk/toolkit/physics/doom/DoomWall.h"
#include "vsdk/toolkit/physics/doom/DoomWallCrossings.h"

class DoomMap;
class DoomMapDynamicState;

/**
The walls of a map that stop a body, as the Doom engine clips the moves of
the player (P_CheckPosition, P_TryMove and P_SlideMove, over the block
map): the one sided lines, the lines that block, the steps up of more than
24 units and the openings lower than the body.  The things of the map are
not obstacles.  Through the two sided walls (throughTwoSidedWalls), only the
one sided lines stop the body: a line with a sector behind it does not stop
it whatever its opening (a closed door, a step, a window), and the body
walks on the floor of the sector where it is.  It keeps its own copy of the
walls of the map, which do not change, and reads the heights of the floors
and the ceilings from a state of the map, which must outlive it: a move
changes the body that it receives
*/
class DoomMapCollision
{
  private:
    // The size of a block of the block map, in fixed point: 128 units
    enum { MAP_BLOCK_SHIFT = FixedPointDefs::FRACBITS + 7 };
    static const long MAP_BLOCK_SIZE;
    // From fixed point to the fraction of a block in fixed point
    enum { MAP_BLOCK_TO_FRACTION = MAP_BLOCK_SHIFT - FixedPointDefs::FRACBITS };
    // The most blocks that a trace crosses
    enum { MAXIMUM_TRACE_BLOCKS = 64 };
    // What a slide keeps away from the wall that stops it
    static const fixed_t SLIDE_MARGIN;

    /**
    The sector of a side of a line, or NO_SECTOR when it has no such side
    */
    static long sectorOfSide(const DoomMap &map, long side);

    /**
    Whether a wall crosses a box (the tests of PIT_CheckLine before the ones of
    the openings)
    */
    static BOOLEAN touches(const DoomWall &wall, const Bounds2Di &box);

  public:
    // The highest step up that a body climbs
    static const fixed_t MAXIMUM_STEP;

  private:
    /// BORROW: state of the map, of the caller; must outlive this object; never deleted here.
    const DoomMapDynamicState &state;
    BOOLEAN throughTwoSidedWalls;
    ArrayList<DoomWall> walls;
    ArrayList<long> subSectorSectors;
    ArrayList<DoomBspNode> nodes;
    DoomLineBlockGrid blockMap;

    /**
    The origin of the block map, in fixed point
    */
    fixed_t blockOriginX() const;
    fixed_t blockOriginY() const;
    BOOLEAN hasBlock(long column, long row) const;
    /**
    P_LineOpening: the top, the bottom and the lowest floor of the opening
    of a two sided wall
    */
    void opening(const DoomWall &wall, fixed_t &top, fixed_t &bottom, fixed_t &lowFloor) const;
    /**
    PIT_CheckLine for the player: false when the wall stops the box
    */
    BOOLEAN checkWall(const DoomWall &wall, const Bounds2Di &box, fixed_t &floorZ, fixed_t &ceilingZ,
                   fixed_t &dropOffZ) const;
    /**
    P_CheckPosition, adding to touched (when it is not null) the walls that
    the box touches and do not stop it
    */
    /// BORROW: `touchedRef`: valid during the call; never deleted here.
    DoomPlacement place(fixed_t x, fixed_t y, fixed_t radius, ArrayList<long> *touchedRef) const;
    /**
    P_PathTraverse: the walls that a trace crosses, with the fractions of
    the trace where it crosses them
    */
    void intercepts(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2, ArrayList<fixed_t> &fractions,
                    ArrayList<long> &crossed) const;
    /**
    P_PathTraverse with PTR_SlideTraverse: the nearest wall that stops the
    body along a trace, when it is nearer than bestFraction
    */
    void traceSlide(const DoomBody &body, fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2, fixed_t &bestFraction,
                    long &bestWall) const;
    /**
    Whether the body stops at a wall crossed by its slide
    */
    BOOLEAN stopsSlide(const DoomBody &body, const DoomWall &wall) const;
    /**
    P_HitSlideLine: the move along the wall
    */
    void slideAlong(const DoomBody &body, const DoomWall &wall, fixed_t &moveX, fixed_t &moveY) const;
    /// BORROW: `crossingsRef`: valid during the call; never deleted here.
    void stairStep(DoomBody &body, DoomWallCrossings *crossingsRef) const;

  public:
    /**
    The walls of a map: with inThroughTwoSidedWalls, only its one sided lines
    stop a body
    */
    DoomMapCollision(const DoomMap &map, const DoomMapDynamicState &inState, BOOLEAN inThroughTwoSidedWalls = FALSE);

    /**
    The sector of the sub sector where a point is (R_PointInSubsector)
    */
    long sectorAt(fixed_t x, fixed_t y) const;
    fixed_t getFloorZ(long sector) const;
    fixed_t getCeilingZ(long sector) const;
    long getWallCount() const;
    const DoomWall &getWall(long i) const;

    /**
    What a body of the given radius finds at a position
    */
    DoomPlacement checkPosition(fixed_t x, fixed_t y, fixed_t radius) const;
    /**
    Moves the body to a position when it fits there; false when it stays.
    The crossings, when they are not null, hear of the walls crossed
    */
    /// BORROW: `crossingsRef`: valid during the call; never deleted here.
    BOOLEAN tryMove(DoomBody &body, fixed_t x, fixed_t y, DoomWallCrossings *crossingsRef = NULL) const;
    /**
    Moves the body along the walls that stop its momentum, and changes its
    momentum to the one along them
    */
    /// BORROW: `crossingsRef`: valid during the call; never deleted here.
    void slideMove(DoomBody &body, DoomWallCrossings *crossingsRef = NULL) const;
    /**
    P_ThingHeightClip, after a floor or a ceiling moved: the floor and the
    ceiling where the body is, with the body on its floor when it stood on
    it, or else under its ceiling; false when the body does not fit there
    */
    BOOLEAN clipHeight(DoomBody &body) const;
    /**
    The walls that a trace from (x1, y1) to (x2, y2) crosses, from the
    nearest one (P_PathTraverse and P_TraverseIntercepts)
    */
    ArrayList<long> wallsAlong(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2) const;
    /**
    The height of the opening of a wall (P_LineOpening), 0 for a one sided
    wall
    */
    fixed_t getOpeningHeight(long wall) const;
};

inline long DoomMapCollision::getWallCount() const
{
    return walls.size();
}

inline const DoomWall &DoomMapCollision::getWall(long i) const
{
    return walls.get(i);
}

#endif
