#ifndef __DOOM_MAP_LINE_PICK__
#define __DOOM_MAP_LINE_PICK__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
A horizontal line of the 3D model of a map of the Doom engine that the user picked in a view of the map
(DoomMapLinePicker): its kind, its index among the lines of the map (-1 when only the model has it) and its point that
is the nearest to the pointer.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomMapLinePick`.
C++ port note: it is a value, copied where Java shares the reference; the
default one is a line of the map without index.
*/
class DoomMapLinePick {
public:
    /// A line of the LINEDEFS lump of the map
    enum { MAP_LINE = 0 };
    /// An edge of the polygon of a leaf of the BSP
    enum { BSP_EDGE = 1 };
    /// An edge between the triangles that such a polygon is drawn with
    enum { TRIANGULATION_EDGE = 2 };

private:
    long kind;
    long line;
    Vector3Dd position;

public:
    DoomMapLinePick();
    DoomMapLinePick(long inKind, long inLine, const Vector3Dd& inPosition);

    long getKind() const;
    long getLine() const;
    const Vector3Dd& getPosition() const;

    /**
    What to tell the user about a line that the map has not; empty for a line
    of the map
    */
    String getNote() const;
};

#endif
