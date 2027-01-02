package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/** `BinarySpacePartitionLinks` and `BinarySpacePartitionLinkValidator` */
class BinarySpacePartitionLinksTest {
    private static final double TOLERANCE = 1e-6;

    private static ArrayList<Vector3Dd> polygon(double... numbers)
    {
        final ArrayList<Vector3Dd> corners = new ArrayList<>();
        for ( int i = 0; i < numbers.length; i += 3 ) {
            corners.add(new Vector3Dd(numbers[i], numbers[i + 1], numbers[i + 2]));
        }
        return corners;
    }

    /** A rectangle in the plane z = 0 */
    private static ArrayList<Vector3Dd> rectangle(double x0, double y0, double x1, double y1)
    {
        return polygon(x0, y0, 0, x1, y0, 0, x1, y1, 0, x0, y1, 0);
    }

    /** The six faces of the cube from -1 to 1 */
    private static ArrayList<ArrayList<Vector3Dd>> cube()
    {
        return new ArrayList<>(List.of(
            polygon(-1, -1, -1, 1, -1, -1, 1, 1, -1, -1, 1, -1), polygon(-1, -1, 1, 1, -1, 1, 1, 1, 1, -1, 1, 1),
            polygon(-1, -1, -1, 1, -1, -1, 1, -1, 1, -1, -1, 1), polygon(-1, 1, -1, 1, 1, -1, 1, 1, 1, -1, 1, 1),
            polygon(-1, -1, -1, -1, 1, -1, -1, 1, 1, -1, -1, 1), polygon(1, -1, -1, 1, 1, -1, 1, 1, 1, 1, -1, 1)));
    }

    private static BinarySpacePartitionSubdivision divide(ArrayList<ArrayList<Vector3Dd>> polygons)
    {
        return BinarySpacePartitionPolygonBuilder.build(polygons,
            new AxisAlignedBoundingBox(new Vector3Dd(-2, -2, -2), new Vector3Dd(2, 2, 2)), TOLERANCE,
            BinarySpacePartitionPolygonBuilder.DEFAULT_SPLIT_WEIGHT);
    }

    private static BinarySpacePartitionLinks linkValid(ArrayList<ArrayList<Vector3Dd>> polygons)
    {
        final BinarySpacePartitionSubdivision subdivision = divide(polygons);
        final BinarySpacePartitionLinks links = BinarySpacePartitionLinks.ofSubdivision(subdivision, polygons);
        assertThat(BinarySpacePartitionLinkValidator.validate(subdivision, links, polygons)).isEmpty();
        return links;
    }

    private static double areaOf(BinarySpacePartitionLinks links, Integer... polygons)
    {
        double area = 0;
        for ( int i = 0; i < links.getLinkCount(); i++ ) {
            if ( links.getLink(i).getPolygons().equals(Arrays.asList(polygons)) ) {
                area += _ConvexPolygon.areaOf(links.getLink(i).getCorners());
            }
        }
        return area;
    }

    /** The model Box of [FUNK1998] */
    @Test
    void given_theFacesOfABox_when_linked_then_hasTheEighteenLinksOfThePaper()
    {
        final BinarySpacePartitionLinks links = linkValid(cube());

        assertThat(links.getLinkCount()).isEqualTo(18);
        assertThat(links.getOpenLinkCount()).isEqualTo(12);
        final int inner = divide(cube()).getTree().findLeaf(new Vector3Dd());
        assertThat(links.getLinksOf(inner)).hasSize(6).allSatisfy(link -> {
            assertThat(links.getLink(link).isOpen()).isFalse();
            assertThat(links.getLinksOf(links.getLink(link).getOtherLeaf(inner))).contains(link);
        });
    }

    @Test
    void given_aPolygonInTheMiddle_when_linked_then_theRestIsOpen()
    {
        final BinarySpacePartitionLinks links = linkValid(new ArrayList<>(List.of(rectangle(-1, -1, 1, 1))));

        assertThat(links.getLinkCount()).isEqualTo(5);
        assertThat(areaOf(links, 0)).isCloseTo(4, within(1e-9));
        assertThat(areaOf(links)).isCloseTo(12, within(1e-9));
    }

    @Test
    void given_polygonsOneOverOther_when_linked_then_thePartOfBothHasBoth()
    {
        final BinarySpacePartitionLinks links = linkValid(new ArrayList<>(List.of(
            rectangle(-1, -1, 0.5, 1), polygon(0, -1, 0, 0, 1, 0, 1, 1, 0, 1, -1, 0), rectangle(1.5, 1.5, 2, 2))));

        assertThat(areaOf(links, 0)).isCloseTo(2, within(1e-9));
        assertThat(areaOf(links, 1)).isCloseTo(1, within(1e-9));
        assertThat(areaOf(links, 0, 1)).isCloseTo(1, within(1e-9));
        assertThat(areaOf(links, 2)).isCloseTo(0.25, within(1e-9));
    }

    @Test
    void given_aWallWithItsCell_when_linked_then_theWayGoesThroughTheWall()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>(List.of(
            polygon(0, -2, -2, 0, 2, -2, 0, 2, 2, 0, -2, 2), polygon(0.1, -2, -2, 0.1, 2, -2, 0.1, 2, 2, 0.1, -2, 2)));

        final BinarySpacePartitionLinks links = linkValid(polygons);

        final BinarySpacePartitionTree tree = divide(polygons).getTree();
        final int wall = tree.findLeaf(new Vector3Dd(0.05, 0, 0));
        assertThat(links.getLinkCount()).isEqualTo(2);
        assertThat(links.getLinksOf(wall)).extracting(link -> links.getLink(link).getOtherLeaf(wall))
            .containsExactlyInAnyOrder(
                tree.findLeaf(new Vector3Dd(-1, 0, 0)), tree.findLeaf(new Vector3Dd(1, 0, 0)));
    }

    @Test
    void given_trianglesAtRandom_when_linked_then_theValidatorPasses()
    {
        for ( int seed = 0; seed < 20; seed++ ) {
            final Random random = new Random(seed);
            final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
            for ( int i = 0; i < 12; i++ ) {
                final double[] numbers = new double[9];
                for ( int j = 0; j < 9; j++ ) {
                    // Some of them in one plane, one over other
                    numbers[j] = i < 4 && j % 3 == 2 ? 0 : 2*random.nextDouble() - 1;
                }
                polygons.add(polygon(numbers));
            }
            linkValid(polygons);
        }
    }

    @Test
    void given_aLeafOfSeveralNodes_when_linked_then_isRefused()
    {
        final AxisAlignedBoundingBox box =
            new AxisAlignedBoundingBox(new Vector3Dd(-2, -2, -2), new Vector3Dd(2, 2, 2));
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(1, 0, 0, 0));
        tree.addPlane(new InfinitePlane(0, 1, 0, 0));
        tree.addNode(0, BinarySpacePartitionElement.ofNode(1), BinarySpacePartitionElement.ofLeaf(0), box);
        tree.addNode(1, BinarySpacePartitionElement.ofLeaf(1), BinarySpacePartitionElement.ofLeaf(0), box);
        tree.addLeaf(box);
        tree.addLeaf(box);
        tree.finish();

        assertThatThrownBy(() -> BinarySpacePartitionLinks.ofTree(tree, TOLERANCE))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> BinarySpacePartitionLinks.ofSubdivision(divide(cube()), new ArrayList<>()))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_linksThatNoPolygonDivided_when_validated_then_hasProblems()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>(List.of(rectangle(-1, -1, 1, 1)));
        final BinarySpacePartitionSubdivision subdivision = divide(polygons);

        final ArrayList<String> problems = BinarySpacePartitionLinkValidator.validate(subdivision,
            BinarySpacePartitionLinks.ofTree(subdivision.getTree(), TOLERANCE), polygons);

        assertThat(problems).hasSize(2).allSatisfy(problem -> assertThat(problem).contains("polygon 0"));
    }
}
