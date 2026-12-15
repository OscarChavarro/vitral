#ifndef __DOOM_MAP_LINE_PICK__
#define __DOOM_MAP_LINE_PICK__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
A horizontal line of the 3D model of a map of the Doom engine that the user picked in a view of the map
(DoomMapLinePicker): its kind, its index among the lines of the map (-1 when only the model has it) and its point that is
the nearest to the pointer.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomMapLinePick`.
C++ port note: it is a value, copied where Java shares the reference; the
default one is a line of the map without index.
*/
class DoomMapLinePick {
public:
    /// A line of the LINEDEFS lump of the map
    static constexpr int MAP_LINE = 0;
    /// An edge of the polygon of a leaf of the BSP
    static constexpr int BSP_EDGE = 1;
    /// An edge between the triangles that such a polygon is drawn with
    static constexpr int TRIANGULATION_EDGE = 2;

private:
    int kind;
    int line;
    Vector3Dd position;

public:
    DoomMapLinePick();
    DoomMapLinePick(int inKind, int inLine, const Vector3Dd& inPosition);

    int getKind() const;
    int getLine() const;
    const Vector3Dd& getPosition() const;

    /**
    What to tell the user about a line that the map has not; empty for a line
    of the map
    */
    java::String getNote() const;
};

#endif
