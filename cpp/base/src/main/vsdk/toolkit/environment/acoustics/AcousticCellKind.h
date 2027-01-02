#ifndef __ACOUSTIC_CELL_KIND__
#define __ACOUSTIC_CELL_KIND__

/** What is in the middle of a cell of an `AcousticSpace` */
enum class AcousticCellKind {
    /// Of a room, a corridor or an opening
    AIR,
    WALL,
    FURNITURE,
    /// Out of the building, and inside of the domain. It is convex in each cell, and not in all of them together
    OUTSIDE
};

#endif
