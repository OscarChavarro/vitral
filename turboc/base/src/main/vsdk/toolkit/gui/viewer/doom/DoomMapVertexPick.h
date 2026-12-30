#ifndef __DOOM_MAP_VERTEX_PICK__
#define __DOOM_MAP_VERTEX_PICK__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A vertex of the 3D model of a map of the Doom engine that the user picked in a view of the map (DoomMapVertexPicker):
its kind, its index among the vertices of the map (-1 when only the model has it) and where it is.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomMapVertexPick`.
C++ port note: it is a value, copied where Java shares the reference; the
default one is a vertex of the map without index.
*/
class DoomMapVertexPick {
public:
    /// A vertex of the VERTEXES lump of the map
    enum { MAP_VERTEX = 0 };
    /// A corner of the polygon of a leaf of the BSP
    enum { BSP_VERTEX = 1 };
    /// An end of a piece of a texture with holes
    enum { TEXTURE_VERTEX = 2 };

private:
    long kind;
    long vertex;
    Vector3Dd position;

public:
    DoomMapVertexPick();
    DoomMapVertexPick(long inKind, long inVertex, const Vector3Dd& inPosition);

    long getKind() const;
    long getVertex() const;
    const Vector3Dd& getPosition() const;

    /**
    What to tell the user about a vertex that the map has not; empty for a
    vertex of the map
    */
    String getNote() const;
};

#endif
