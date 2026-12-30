package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._ConstrainedTriangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Triangulation2.LocateType;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Checks the mesh itself, with points and constraints in small integer grids,
where the collinear and the cocircular points are the usual case and all the
coordinates are exact.
*/
class _ConstrainedMeshTest
{
    private static final int GRID_SIZE = 8;

    /** The triangles cover the area once, and no edge without constraint can be flipped. */
    private static void checkMesh(_ConstrainedMesh mesh, double area)
    {
        double sum = 0;
        for ( _DelaunayMeshFaceBase2 face : mesh.finiteFaceHandles() ) {
            double faceArea = _ConstrainedMesh.signedArea(mesh, face);
            assertThat(faceArea).isPositive();
            sum += faceArea;
            for ( int i = 0; i < 3; ++i ) {
                assertThat(mesh.isFlippable(face, i)).isFalse();
            }
        }
        assertThat(sum).isCloseTo(area, within(1e-9));
    }

    private static void insertSquare(_ConstrainedMesh mesh, _DelaunayMeshVertexBase2[][] vertices)
    {
        for ( int i = 0; i < 4; ++i ) {
            int x = i % 2 * GRID_SIZE;
            int y = i / 2 * GRID_SIZE;
            vertices[x][y] = mesh.insert(new Vector2Dd(x, y));
        }
    }

    /**
    Goes from one vertex to the other by constrained edges. The crossings of
    constraints are rounded, so the edges are on the line except for that.
    */
    private static void checkConstraint(_ConstrainedMesh mesh, _DelaunayMeshVertexBase2 start,
        _DelaunayMeshVertexBase2 to)
    {
        _DelaunayMeshVertexBase2 from = start;
        while ( from != to ) {
            double dx = to.point().x() - from.point().x();
            double dy = to.point().y() - from.point().y();
            double length = Math.hypot(dx, dy);
            double advance = length + 1e-12;
            _DelaunayMeshVertexBase2 next = null;
            for ( _DelaunayMeshFaceBase2 face : mesh.finiteFaceHandles() ) {
                for ( int i = 0; i < 3; ++i ) {
                    _DelaunayMeshVertexBase2 v = face.vertex((i + 1) % 3) == from ? face.vertex((i + 2) % 3) :
                        face.vertex((i + 1) % 3);
                    if ( !face.isConstrained(i) || !face.hasVertex(from) || face.vertex(i) == from ) {
                        continue;
                    }
                    double x = v.point().x() - from.point().x();
                    double y = v.point().y() - from.point().y();
                    double t = (x * dx + y * dy) / length;
                    if ( Math.abs(x * dy - y * dx) / length < 1e-12 && t > 0 && t <= advance ) {
                        next = v;
                        advance = t;
                    }
                }
            }
            assertThat(next).isNotNull();
            from = next;
        }
    }

    private static LocateType locate(_ConstrainedMesh mesh, double x, double y, _DelaunayMeshFaceBase2[] face,
        int[] index)
    {
        LocateType[] type = new LocateType[1];
        face[0] = mesh.locate(new Vector2Dd(x, y), type, index, null);
        return type[0];
    }

    @Test
    void given_pointsOfAGrid_when_insertedAndRemoved_then_theMeshIsDelaunay()
    {
        // 1. Arrange
        Random random = new Random(3);
        _ConstrainedMesh mesh = new _ConstrainedMesh();
        _DelaunayMeshVertexBase2[][] vertices = new _DelaunayMeshVertexBase2[GRID_SIZE + 1][GRID_SIZE + 1];
        insertSquare(mesh, vertices);
        int count = 4;

        for ( int k = 0; k < 600; ++k ) {
            int x = random.nextInt(GRID_SIZE + 1);
            int y = random.nextInt(GRID_SIZE + 1);
            boolean isCorner = x % GRID_SIZE == 0 && y % GRID_SIZE == 0;

            // Action
            if ( vertices[x][y] == null ) {
                vertices[x][y] = mesh.insert(new Vector2Dd(x, y));
                ++count;
            } else if ( isCorner || random.nextInt(4) == 0 ) {
                // The same point is the same vertex
                assertThat(mesh.insert(new Vector2Dd(x, y))).isSameAs(vertices[x][y]);
            } else {
                mesh.remove(vertices[x][y]);
                vertices[x][y] = null;
                --count;
            }

            // Assert
            assertThat(mesh.numberOfVertices()).isEqualTo(count);
            checkMesh(mesh, GRID_SIZE * GRID_SIZE);
        }
    }

    @Test
    void given_constraintsOfAGrid_when_inserted_then_theyAreEdgesOfTheMesh()
    {
        // Horizontal, vertical and at 45 degrees, to have many overlaps and common points
        int[][] directions = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
        Random random = new Random(4);

        for ( int k = 0; k < 40; ++k ) {
            // 1. Arrange
            _ConstrainedMesh mesh = new _ConstrainedMesh();
            ArrayList<_DelaunayMeshVertexBase2> ends = new ArrayList<>();
            insertSquare(mesh, new _DelaunayMeshVertexBase2[GRID_SIZE + 1][GRID_SIZE + 1]);

            for ( int j = 0; j < 12; ++j ) {
                int[] direction = directions[random.nextInt(4)];
                int length = 1 + random.nextInt(GRID_SIZE);
                int x = random.nextInt(GRID_SIZE + 1);
                int y = random.nextInt(GRID_SIZE + 1);
                int endX = x + length * direction[0];
                int endY = y + length * direction[1];
                if ( endX > GRID_SIZE || endY > GRID_SIZE || endY < 0 ) {
                    continue;
                }
                _DelaunayMeshVertexBase2 a = mesh.insert(new Vector2Dd(x, y));
                _DelaunayMeshVertexBase2 b = mesh.insert(new Vector2Dd(endX, endY));
                ends.add(a);
                ends.add(b);

                // Action
                mesh.insertConstraint(a, b);

                // Assert
                for ( int i = 0; i < ends.size(); i += 2 ) {
                    checkConstraint(mesh, ends.get(i), ends.get(i + 1));
                }
                checkMesh(mesh, GRID_SIZE * GRID_SIZE);
            }
        }
    }

    @Test
    void given_collinearPoints_when_located_then_theirPlaceInTheLineIsGiven()
    {
        // 1. Arrange
        int[] order = {2, 5, 0, 4, 1, 3};
        _ConstrainedMesh mesh = new _ConstrainedMesh();
        _DelaunayMeshVertexBase2[] vertices = new _DelaunayMeshVertexBase2[6];
        _DelaunayMeshFaceBase2[] face = new _DelaunayMeshFaceBase2[1];
        int[] index = new int[1];
        assertThat(locate(mesh, 0, 0, face, index)).isEqualTo(LocateType.OUTSIDE_AFFINE_HULL);
        assertThat(mesh.dimension()).isEqualTo(-1);

        // Action
        for ( int i = 0; i < 6; ++i ) {
            vertices[order[i]] = mesh.insert(new Vector2Dd(order[i], 2 * order[i]));
            assertThat(mesh.dimension()).isEqualTo(i == 0 ? 0 : 1);
            assertThat(locate(mesh, order[i], 2 * order[i], face, index)).isEqualTo(LocateType.VERTEX);
        }

        // Assert
        for ( int i = 0; i < 6; ++i ) {
            assertThat(locate(mesh, i, 2 * i, face, index)).isEqualTo(LocateType.VERTEX);
            assertThat(face[0].vertex(index[0])).isSameAs(vertices[i]);
            assertThat(locate(mesh, i + 0.5, 2 * i + 1, face, index))
                .isEqualTo(i < 5 ? LocateType.EDGE : LocateType.OUTSIDE_CONVEX_HULL);
            if ( i < 5 ) {
                assertThat(face[0].hasVertex(vertices[i])).isTrue();
                assertThat(face[0].hasVertex(vertices[i + 1])).isTrue();
            }
        }
        assertThat(locate(mesh, -1, -2, face, index)).isEqualTo(LocateType.OUTSIDE_CONVEX_HULL);
        assertThat(locate(mesh, 2, 5, face, index)).isEqualTo(LocateType.OUTSIDE_AFFINE_HULL);
    }

    @Test
    void given_aMesh_when_itsVerticesAreRemoved_then_itsDimensionDecreases()
    {
        // 1. Arrange
        // Five points on a line and one out of it
        _ConstrainedMesh mesh = new _ConstrainedMesh();
        _DelaunayMeshVertexBase2[] vertices = new _DelaunayMeshVertexBase2[5];
        for ( int i = 0; i < 5; ++i ) {
            vertices[i] = mesh.insert(new Vector2Dd(i, i));
        }
        _DelaunayMeshVertexBase2 apex = mesh.insert(new Vector2Dd(0, 4));
        assertThat(mesh.dimension()).isEqualTo(2);
        checkMesh(mesh, 8);

        // Action
        mesh.remove(vertices[2]);

        // Assert
        assertThat(mesh.dimension()).isEqualTo(2);
        checkMesh(mesh, 8);

        // Action
        mesh.remove(apex);

        // Assert
        int[] order = {1, 4, 0, 3};
        int[] dimensions = {1, 1, 0, -1};
        assertThat(mesh.dimension()).isEqualTo(1);
        for ( int i = 0; i < 4; ++i ) {
            // Action
            mesh.remove(vertices[order[i]]);

            // Assert
            assertThat(mesh.numberOfVertices()).isEqualTo(3 - i);
            assertThat(mesh.dimension()).isEqualTo(dimensions[i]);
        }

        // Action
        mesh.insert(new Vector2Dd(0, 0));
        mesh.insert(new Vector2Dd(1, 0));
        mesh.insert(new Vector2Dd(0, 1));

        // Assert
        checkMesh(mesh, 0.5);
    }

    /** The new vertex is in the circles of hundreds of triangles, one after the other. */
    @Test
    void given_aLongStripOfTriangles_when_aPointFlipsThem_then_theMeshIsDelaunay()
    {
        // 1. Arrange
        int n = 400;
        _ConstrainedMesh mesh = new _ConstrainedMesh();
        double area = 0;
        for ( int i = 0; i < n; ++i ) {
            double x = i - n / 2;
            mesh.insert(new Vector2Dd(x, x * x / 1024));
        }
        for ( _DelaunayMeshFaceBase2 face : mesh.finiteFaceHandles() ) {
            area += _ConstrainedMesh.signedArea(mesh, face);
        }

        // Action
        _DelaunayMeshVertexBase2 v = mesh.insert(new Vector2Dd(0.25, 38));

        // Assert
        checkMesh(mesh, area);
        int degree = 0;
        for ( _DelaunayMeshFaceBase2 face : mesh.finiteFaceHandles() ) {
            degree += face.hasVertex(v) ? 1 : 0;
        }
        assertThat(degree).isGreaterThan(100);
    }

    /** When a crossing can not be computed, the nearest end to the other segment takes its place. */
    @Test
    void given_segments_when_askingForTheNearestEnd_then_itsPlaceIsGiven()
    {
        // 1. Arrange
        // One end of each case is at 1 from the other segment, and the others are farther
        double[][] cases = {{5, 1, 5, -4, 0, 0, 9, 0}, {5, 4, 5, -1, 0, 0, 9, 0},
            {0, 0, 9, 0, 5, 1, 5, -4}, {0, 0, 9, 0, 5, 4, 5, -1}};

        for ( int k = 0; k < 4; ++k ) {
            double[] v = cases[k];
            Vector2Dd a = new Vector2Dd(v[0], v[1]);
            Vector2Dd b = new Vector2Dd(v[2], v[3]);
            Vector2Dd c = new Vector2Dd(v[4], v[5]);
            Vector2Dd d = new Vector2Dd(v[6], v[7]);
            Vector2Dd point = new Vector2Dd();

            // Action
            int nearest = _ConstrainedTriangulation2.limitIntersection(a, b, c, d);
            boolean found = _ConstrainedTriangulation2.intersection(a, b, c, d, point);

            // Assert
            assertThat(nearest).isEqualTo(k);
            assertThat(found).isTrue();
            assertThat(point.x()).isEqualTo(5);
            assertThat(point.y()).isZero();
            assertThat(_ConstrainedTriangulation2.intersection(
                a, b, new Vector2Dd(20, 0), new Vector2Dd(21, 0), point)).isFalse();
        }
    }
}
