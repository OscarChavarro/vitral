package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidMeshConstructions;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologyEditing;

/**
Set of unit cells of a grid. Set operations on it are exact: the volume is
the number of cells, and it is known whether the boundary is a manifold. Two
of them have every kind of contact between faces, edges and vertices. The
solid is built without set operations.
*/
final class CellSolid
{
    /** Cells per axis. */
    static final int SIZE = 4;

    /** The grid with a layer of empty cells around it. */
    private static final int PADDED = SIZE + 2;

    private final boolean[] cells = new boolean[PADDED * PADDED * PADDED];

    private static int index(int x, int y, int z)
    {
        return ((x + 1) * PADDED + y + 1) * PADDED + z + 1;
    }

    boolean has(int x, int y, int z)
    {
        return cells[index(x, y, z)];
    }

    /** Fills or empties the cells from a corner to the opposite one. */
    void set(int x0, int y0, int z0, int x1, int y1, int z1, boolean value)
    {
        int x;
        int y;
        int z;

        for ( x = x0; x < x1; x++ ) {
            for ( y = y0; y < y1; y++ ) {
                for ( z = z0; z < z1; z++ ) {
                    cells[index(x, y, z)] = value;
                }
            }
        }
    }

    /** Boxes of 6 numbers each: a corner and the opposite one. */
    static CellSolid ofBoxes(int... corners)
    {
        CellSolid solid = new CellSolid();
        int i;

        for ( i = 0; i < corners.length; i += 6 ) {
            solid.set(corners[i], corners[i + 1], corners[i + 2],
                corners[i + 3], corners[i + 4], corners[i + 5], true);
        }
        return solid;
    }

    int volume()
    {
        int count = 0;
        int i;

        for ( i = 0; i < cells.length; i++ ) {
            count += cells[i] ? 1 : 0;
        }
        return count;
    }

    CellSolid combine(CellSolid other, int op)
    {
        CellSolid result = new CellSolid();
        int i;

        for ( i = 0; i < cells.length; i++ ) {
            boolean a = cells[i];
            boolean b = other.cells[i];
            result.cells[i] =
                op == PolyhedralBoundedSolidModeler.UNION ? a || b :
                op == PolyhedralBoundedSolidModeler.INTERSECTION ? a && b :
                a && !b;
        }
        return result;
    }

    /**
    True when around every point of the grid the full cells are connected by
    their faces, and the empty ones too.
    */
    boolean isManifold()
    {
        int x;
        int y;
        int z;

        for ( x = 0; x <= SIZE; x++ ) {
            for ( y = 0; y <= SIZE; y++ ) {
                for ( z = 0; z <= SIZE; z++ ) {
                    int corner = cellsAround(x, y, z);
                    if ( !isConnected(corner) || !isConnected(~corner & 255) ) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    /** One bit for each of the 8 cells around a point. */
    private int cellsAround(int x, int y, int z)
    {
        int bits = 0;
        int k;

        for ( k = 0; k < 8; k++ ) {
            if ( has(x - 1 + (k & 1), y - 1 + ((k >> 1) & 1),
                     z - 1 + ((k >> 2) & 1)) ) {
                bits |= 1 << k;
            }
        }
        return bits;
    }

    private static boolean isConnected(int bits)
    {
        int reached = bits & -bits;
        int step;
        int k;

        for ( step = 0; step < 8; step++ ) {
            for ( k = 0; k < 8; k++ ) {
                if ( (reached & (1 << k)) != 0 ) {
                    reached |= bits & ((1 << (k ^ 1)) | (1 << (k ^ 2)) |
                        (1 << (k ^ 4)));
                }
            }
        }
        return reached == bits;
    }

    PolyhedralBoundedSolid toSolid(Matrix4x4d motion)
    {
        int points = SIZE + 1;
        int[] vertexAt = new int[points * points * points];
        List<Vector3Dd> positions = new ArrayList<Vector3Dd>();
        List<int[]> faces = new ArrayList<int[]>();
        int x;
        int y;
        int z;
        int axis;
        int side;
        int i;

        for ( x = 0; x < SIZE; x++ ) {
            for ( y = 0; y < SIZE; y++ ) {
                for ( z = 0; z < SIZE; z++ ) {
                    for ( axis = 0; has(x, y, z) && axis < 3; axis++ ) {
                        for ( side = 0; side < 2; side++ ) {
                            int step = side == 1 ? 1 : -1;
                            if ( has(x + (axis == 0 ? step : 0),
                                     y + (axis == 1 ? step : 0),
                                     z + (axis == 2 ? step : 0)) ) {
                                continue;
                            }
                            int[] face = new int[4];
                            for ( i = 0; i < 4; i++ ) {
                                int[] p = { x, y, z };
                                p[axis] += side;
                                p[(axis + 1) % 3] += i == 1 || i == 2 ? 1 : 0;
                                p[(axis + 2) % 3] += i >= 2 ? 1 : 0;
                                int key = (p[0] * points + p[1]) * points +
                                    p[2];
                                if ( vertexAt[key] == 0 ) {
                                    positions.add(motion.multiply(
                                        new Vector3Dd(p[0], p[1], p[2])));
                                    vertexAt[key] = positions.size();
                                }
                                face[side == 1 ? i : 3 - i] =
                                    vertexAt[key] - 1;
                            }
                            faces.add(face);
                        }
                    }
                }
            }
        }

        PolyhedralBoundedSolid solid = PolyhedralBoundedSolidMeshConstructions
            .createFromPolygonMesh(positions, faces);
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);
        return solid;
    }
}
