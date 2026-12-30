package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.Arrow;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.environment.geometry.volume.Tube;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the tessellation of the geometries drawn as triangle meshes.
*/
class GeometryTessellatorTest
{
    private static final double EPS = 1.0e-6;

    @Test
    void given_equalCones_when_keysComputed_then_areEqualAndDifferFromOtherCones()
    {
        // 1. Arrange
        Cone a = new Cone(1, 0.5, 2);
        Cone b = new Cone(1, 0.5, 2);
        Cone c = new Cone(1, 0.25, 2);

        // Action
        String ka = GeometryTessellator.meshKey(a);

        // Assert
        assertThat(ka).isEqualTo("cone/1.0/0.5/2.0");
        assertThat(GeometryTessellator.meshKey(b)).isEqualTo(ka);
        assertThat(GeometryTessellator.meshKey(c)).isNotEqualTo(ka);
    }

    @Test
    void given_unsupportedGeometry_when_tessellated_then_isNull()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays =
            GeometryTessellator.tessellate(sphere, true);

        // Assert
        assertThat(arrays).isNull();
        assertThat(GeometryTessellator.meshKey(sphere)).isNull();
    }

    @Test
    void given_cone_when_tessellated_then_sideAndBothCaps()
    {
        // 1. Arrange
        Cone cone = new Cone(1, 0.5, 2);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays =
            GeometryTessellator.tessellate(cone, false);

        // Assert
        int slices = GeometryTessellator.SLICES;
        assertThat(arrays.getVertexCount()).isEqualTo((2 * slices + 2 * slices) * 3);
        assertThat(arrays.getTangents()).isNull();
    }

    @Test
    void given_arrow_when_tessellatedWithSlices_then_shaftCapHeadAndRing()
    {
        // 1. Arrange
        Arrow arrow = new Arrow(1.0, 0.5, 0.1, 0.2);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays =
            GeometryTessellator.tessellateArrow(arrow, 16, true);

        // Assert
        // Shaft side (2 per slice), bottom cap (1), head cone (1), ring (2)
        assertThat(arrays.getVertexCount()).isEqualTo(16 * 6 * 3);
        assertThat(arrays.getTangents()).isNotNull();
        float maxZ = 0;
        for ( int i = 2; i < arrays.getPositions().length; i += 3 ) {
            maxZ = Math.max(maxZ, arrays.getPositions()[i]);
        }
        assertThat((double)maxZ).isCloseTo(1.5, offset(EPS));
        assertThat(GeometryTessellator.meshKey(arrow))
            .isEqualTo("arrow/1.0/0.5/0.1/0.2");
    }

    @Test
    void given_box_when_tessellated_then_sixFacesLookOutside()
    {
        // 1. Arrange
        Box box = new Box(2, 4, 6);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays =
            GeometryTessellator.tessellate(box, false);

        // Assert
        assertThat(arrays.getVertexCount()).isEqualTo(6 * 2 * 3);
        float[] p = arrays.getPositions();
        float[] n = arrays.getNormals();
        for ( int t = 0; t < arrays.getVertexCount(); t += 3 ) {
            Vector3Dd a = new Vector3Dd(p[3 * t], p[3 * t + 1], p[3 * t + 2]);
            Vector3Dd b = new Vector3Dd(p[3 * t + 3], p[3 * t + 4], p[3 * t + 5]);
            Vector3Dd c = new Vector3Dd(p[3 * t + 6], p[3 * t + 7], p[3 * t + 8]);
            Vector3Dd normal = new Vector3Dd(n[3 * t], n[3 * t + 1], n[3 * t + 2]);
            assertThat(b.subtract(a).crossProduct(c.subtract(a))
                .dotProduct(normal)).isGreaterThan(0);
        }
        assertThat(arrays.getCharacteristicSize()).isCloseTo(6, offset(EPS));
    }

    @Test
    void given_torus_when_tessellated_then_pointsAreOnItsSurface()
    {
        // 1. Arrange
        Torus torus = new Torus(2, 0.5);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays =
            GeometryTessellator.tessellate(torus, false);

        // Assert
        assertThat(arrays.getVertexCount()).isEqualTo(
            GeometryTessellator.TORUS_MAJOR_SEGMENTS *
            GeometryTessellator.TORUS_MINOR_SEGMENTS * 6);
        float[] p = arrays.getPositions();
        for ( int i = 0; i < p.length; i += 3 ) {
            double ring = Math.sqrt(p[i] * p[i] + p[i + 1] * p[i + 1]) - 2;
            assertThat(Math.sqrt(ring * ring + p[i + 2] * p[i + 2]))
                .isCloseTo(0.5, offset(EPS));
        }
    }

    @Test
    void given_torusSegments_when_tessellated_then_gridOfThoseQuads()
    {
        // 1. Arrange
        Torus torus = new Torus(2, 0.5);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays =
            GeometryTessellator.tessellateTorus(torus, 10, 6, false);

        // Assert
        assertThat(arrays.getVertexCount()).isEqualTo(10 * 6 * 6);
        float[] n = arrays.getNormals();
        assertThat((double)n[0]).isCloseTo(1, offset(EPS));
        assertThat((double)n[2]).isCloseTo(0, offset(EPS));
    }

    @Test
    void given_washer_when_tessellated_then_isADoubleSidedRing()
    {
        // 1. Arrange
        Tube washer = new Tube(0.5, 1, 0);
        Tube tube = new Tube(0.5, 1, 2);

        // Action
        TriangleArrayBuilder.TriangleArrays ring =
            GeometryTessellator.tessellate(washer, false);
        TriangleArrayBuilder.TriangleArrays walls =
            GeometryTessellator.tessellate(tube, false);

        // Assert
        int slices = GeometryTessellator.SLICES;
        assertThat(washer.isWasher()).isTrue();
        assertThat(ring.getFrontVertexCount()).isEqualTo(slices * 2 * 3);
        assertThat(ring.getVertexCount()).isEqualTo(2 * slices * 2 * 3);
        // External and internal walls, and two rings
        assertThat(walls.getVertexCount()).isEqualTo(4 * slices * 2 * 3);
    }

    @Test
    void given_squarePrism_when_tessellated_then_wallsAndCaps()
    {
        // 1. Arrange
        Prism prism = new Prism(4, 1, 2);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays =
            GeometryTessellator.tessellate(prism, false);

        // Assert
        // 4 walls of 2 triangles, and 2 caps of 2 triangles
        assertThat(arrays.getVertexCount()).isEqualTo((4 * 2 + 2 * 2) * 3);
        assertThat(GeometryTessellator.meshKey(prism)).startsWith("prism/2.0/4/");
    }

    @Test
    void given_plane_when_shownMinMaxComputed_then_isASquareAroundTheClosestPoint()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(0, 0, 2, -6);

        // Action
        double[] minmax = GeometryTessellator.calculateInfinitePlaneShownMinMax(plane);
        TriangleArrayBuilder.TriangleArrays arrays =
            GeometryTessellator.tessellate(plane, false);

        // Assert
        double h = GeometryTessellator.INFINITE_PLANE_SIZE / 2;
        assertThat(minmax[0]).isCloseTo(-h, offset(EPS));
        assertThat(minmax[4]).isCloseTo(h, offset(EPS));
        assertThat(minmax[2]).isCloseTo(3, offset(EPS));
        assertThat(minmax[5]).isCloseTo(3, offset(EPS));
        int tiles = GeometryTessellator.INFINITE_PLANE_TILES;
        assertThat(arrays.getFrontVertexCount()).isEqualTo(tiles * tiles * 6);
        assertThat(arrays.getVertexCount()).isEqualTo(2 * tiles * tiles * 6);
    }
}
