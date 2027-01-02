package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;
import java.util.List;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class SolidSkinTest
{
    private static final double TOLERANCE = 1.0e-5;
    private static final int FUZZ_COUNT = 150;

    /** A prism of points `x, y, x, y...` */
    private static PolyhedralBoundedSolid prism(double bottom, double top, double... outline)
    {
        return PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(polygon(bottom, outline), top - bottom);
    }

    private static PolyhedralBoundedSolid box(
        double x0, double y0, double z0, double x1, double y1, double z1)
    {
        return prism(z0, z1, x0, y0, x1, y0, x1, y1, x0, y1);
    }

    private static PolyhedralBoundedSolid subtract(PolyhedralBoundedSolid first, PolyhedralBoundedSolid second)
    {
        return PolyhedralBoundedSolidModeler.setOp(first, second, PolyhedralBoundedSolidModeler.SUBTRACT);
    }

    private static ArrayList<Vector3Dd> polygon(double height, double... outline)
    {
        ArrayList<Vector3Dd> points = new ArrayList<>();
        for ( int i = 0; i < outline.length; i += 2 ) {
            points.add(new Vector3Dd(outline[i], outline[i + 1], height));
        }
        return points;
    }

    private static SolidSurfaceClaim top(int slot, int order, double... outline)
    {
        return new SolidSurfaceClaim(polygon(1.0, outline), slot, order);
    }

    /** One slot for all the sides of a solid: what is not claimed by another */
    private static ArrayList<SolidSurfaceClaim> withAllFaces(PolyhedralBoundedSolid solid, int slot,
        SolidSurfaceClaim... others)
    {
        ArrayList<SolidSurfaceClaim> claims = new ArrayList<>(List.of(others));
        SolidSkin whole = new SolidSkin(solid, new ArrayList<>(), TOLERANCE);
        for ( SolidSkinFace face : whole.getFaces() ) {
            ArrayList<Vector3Dd> outline = new ArrayList<>();
            face.getContours().get(0).forEach(point -> outline.add(face.getPlane().unproject(point)));
            claims.add(new SolidSurfaceClaim(outline, slot, 100));
        }
        return claims;
    }

    private static SolidSkinFace topFace(SolidSkin skin)
    {
        return skin.getFaces().stream().filter(face -> face.getPlane().getNormal().z() > 0.9).findFirst().orElseThrow();
    }

    private static double areaOf(SolidSkin skin, int slot)
    {
        return skin.getFaces().stream().flatMap(face -> face.getRegions().stream())
            .filter(region -> region.getSlot() == slot).mapToDouble(SolidSkinRegion::getArea).sum();
    }

    private static List<SolidSkinPatch> patchesOf(SolidSkin skin, SolidSkinPatchBuilder builder, int slot)
    {
        return builder.build(skin).stream().filter(patch -> patch.getSlot() == slot).toList();
    }

    private static void check(SolidSkin skin)
    {
        assertThat(SolidSkinValidator.validate(skin, new SolidSkinGridPatchBuilder(0.0, 0.0, 0.0).build(skin), true))
            .isEmpty();
        assertThat(SolidSkinValidator.validate(skin, new SolidSkinGridPatchBuilder(1.0, 2.0, 0.25).build(skin), true))
            .isEmpty();
        assertThat(SolidSkinValidator.validate(skin, new SolidSkinLargestPatchBuilder().build(skin), false))
            .isEmpty();
    }

    @Test
    void given_claimsOverAFace_when_skinned_then_theLowestOrderWinsAndLargeOnesAreCut()
    {
        PolyhedralBoundedSolid solid = box(0, 0, 0, 4, 2, 1);

        SolidSkin skin = new SolidSkin(solid, withAllFaces(solid, 0,
            top(1, 2, -5, -5, 2, -5, 2, 9, -5, 9), top(2, 1, 1, 0.5, 3, 0.5, 3, 1.5, 1, 1.5)), TOLERANCE);

        assertThat(areaOf(skin, 1)).isCloseTo(3.0, within(1.0e-9));
        assertThat(areaOf(skin, 2)).isCloseTo(2.0, within(1.0e-9));
        assertThat(areaOf(skin, 0)).isCloseTo(3.0 + 8.0 + 12.0, within(1.0e-9));
        check(skin);
    }

    @Test
    void given_aFaceWithItsHoleFirst_when_skinned_then_itStillLooksToItsSide()
    {
        PolyhedralBoundedSolid solid = subtract(box(0, 0, 0, 4, 4, 1), box(1, 1, 0.5, 3, 3, 2));
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            var loops = solid.getPolygonsList().get(i).getBoundariesList();
            if ( loops.size() == 2 ) {
                var first = loops.get(0);
                loops.remove(0);
                loops.add(first);
            }
        }

        SolidSkin skin = new SolidSkin(solid, new ArrayList<>(List.of(top(1, 1, 0, 0, 4, 0, 4, 4, 0, 4))), TOLERANCE);

        assertThat(areaOf(skin, 1)).isCloseTo(12.0, within(1.0e-9));
    }

    @Test
    void given_aClaimThatLooksToTheOtherSide_when_skinned_then_takesNothing()
    {
        PolyhedralBoundedSolid solid = box(0, 0, 0, 4, 2, 1);

        SolidSkin skin = new SolidSkin(solid,
            withAllFaces(solid, 0, top(1, 1, 0, 0, 0, 2, 4, 2, 4, 0)), TOLERANCE);

        assertThat(areaOf(skin, 1)).isZero();
    }

    @Test
    void given_aPlaceWithoutClaim_when_validated_then_isReportedWithItsPlace()
    {
        PolyhedralBoundedSolid solid = box(0, 0, 0, 4, 2, 1);
        ArrayList<SolidSurfaceClaim> claims = withAllFaces(solid, 0);
        claims.removeIf(claim -> claim.getNormal().z() > 0.9);
        claims.add(top(1, 0, 0, 0, 3, 0, 3, 2, 0, 2));

        SolidSkin skin = new SolidSkin(solid, claims, TOLERANCE);

        assertThat(areaOf(skin, SolidSkin.UNCLAIMED)).isCloseTo(2.0, within(1.0e-9));
        assertThat(SolidSkinValidator.validate(skin, new SolidSkinGridPatchBuilder(0.0, 0.0, 0.0).build(skin), true))
            .hasSize(1).first().asString().contains("nothing claims 2.0").contains("1.0)");
    }

    @Test
    void given_aClaimWithAHole_when_skinned_then_theHoleIsOfAnother()
    {
        PolyhedralBoundedSolid solid = box(0, 0, 0, 4, 4, 1);
        SolidSurfaceClaim ring = top(1, 1, 0, 0, 4, 0, 4, 4, 0, 4);
        ring.addHole(polygon(1.0, 1, 1, 3, 1, 3, 3, 1, 3));

        SolidSkin skin = new SolidSkin(solid, withAllFaces(solid, 0, ring), TOLERANCE);

        assertThat(areaOf(skin, 1)).isCloseTo(12.0, within(1.0e-9));
        // A ring has 4 convex parts, and no fewer
        assertThat(patchesOf(skin, new SolidSkinLargestPatchBuilder(), 1)).hasSize(4);
        check(skin);
    }

    @Test
    void given_twoRegionsSideBySide_when_divided_then_theCornersOfOneAreInTheOther()
    {
        // The corner of the small one is in the middle of the side of the large one
        PolyhedralBoundedSolid solid = box(0, 0, 0, 4, 2, 1);
        SolidSkin skin = new SolidSkin(solid, withAllFaces(solid, 0,
            top(1, 1, 0, 0, 2, 0, 2, 2, 0, 2), top(2, 2, 2, 0, 4, 0, 4, 0.5, 2, 0.5)), TOLERANCE);

        List<SolidSkinPatch> patches = patchesOf(skin, new SolidSkinGridPatchBuilder(0.0, 0.0, 0.0), 1);

        assertThat(patches).hasSize(2);
        assertThat(patches).allMatch(patch -> patch.getCorners().stream()
            .anyMatch(corner -> corner.distance(new Vector3Dd(2, 0.5, 1)) < TOLERANCE));
    }

    @Test
    void given_sizesAndProportions_when_divided_then_noPatchGoesOver()
    {
        PolyhedralBoundedSolid solid = box(0, 0, 0, 7, 0.3, 1);
        SolidSkin skin = new SolidSkin(solid, withAllFaces(solid, 0), TOLERANCE);

        for ( SolidSkinPatch patch : new SolidSkinGridPatchBuilder(1.5, 4.0, 0.1).build(skin) ) {
            double side1 = patch.getCorners().get(0).distance(patch.getCorners().get(1));
            double side2 = patch.getCorners().get(1).distance(patch.getCorners().get(2));
            assertThat(Math.max(side1, side2)).isLessThanOrEqualTo(1.5 + 1.0e-9);
            assertThat(Math.max(side1, side2) / Math.min(side1, side2)).isLessThanOrEqualTo(4.0 + 1.0e-5);
        }
    }

    @Test
    void given_wrongPatches_when_validated_then_eachProblemIsReported()
    {
        // 1. Arrange: a top of 2 x 2 rectangles
        PolyhedralBoundedSolid solid = box(0, 0, 0, 2, 2, 1);
        SolidSkin skin = new SolidSkin(solid, withAllFaces(solid, 0), TOLERANCE);
        ArrayList<SolidSkinPatch> valid = new SolidSkinGridPatchBuilder(1.0, 0.0, 0.0).build(skin);
        SolidSkinPatch patch = valid.stream().filter(each -> each.getNormal().z() > 0.9).findFirst().orElseThrow();
        Vector3Dd[] moves = {new Vector3Dd(0, 0, 0.1), new Vector3Dd(0.5, 0, 0), new Vector3Dd(-9, 0, 0)};
        String[] problems = {"out of the plane", "the same place", "goes out of its region"};

        for ( int i = 0; i < moves.length; i++ ) {
            // Action
            ArrayList<Vector3Dd> corners = new ArrayList<>();
            for ( Vector3Dd corner : patch.getCorners() ) {
                corners.add(corner.add(moves[i]));
            }
            ArrayList<SolidSkinPatch> wrong = new ArrayList<>(valid);
            wrong.set(valid.indexOf(patch), new SolidSkinPatch(
                0, patch.getFace(), patch.getRegion(), patch.getNormal(), corners));

            // Assert
            assertThat(String.join("\n", SolidSkinValidator.validate(skin, wrong, true))).contains(problems[i]);
        }
        valid.remove(patch);
        assertThat(SolidSkinValidator.validate(skin, valid, true)).hasSize(1).first().asString().contains("m2");
    }

    @Test
    void given_twoLinesVeryNear_when_divided_then_theProportionDoesNotFillTheRegion()
    {
        PolyhedralBoundedSolid solid = box(0, 0, 0, 4, 4, 1);
        SolidSkin skin = new SolidSkin(solid, withAllFaces(solid, 0,
            top(1, 1, 0, 0, 2, 0, 2, 4, 0, 4), top(2, 2, 2, 1, 3, 1, 3, 2, 2, 2),
            top(3, 3, 2, 2.001, 3, 2.001, 3, 3, 2, 3)), TOLERANCE);

        // 2 m in parts of 0.25 m, and its height of 4 m has 4 lines inside
        assertThat(patchesOf(skin, new SolidSkinGridPatchBuilder(0.0, 4.0, 0.25), 1)).hasSizeLessThan(8 * 20);
    }

    @Test
    void given_slotsOfOneGroup_when_grouped_then_theirRegionsAreJoined()
    {
        PolyhedralBoundedSolid solid = box(0, 0, 0, 4, 2, 1);
        SolidSkin skin = new SolidSkin(solid, withAllFaces(solid, 0,
            top(1, 1, 0, 0, 2, 0, 2, 2, 0, 2), top(2, 2, 2, 0, 4, 0, 4, 2, 2, 2)), TOLERANCE);

        SolidSkin grouped = skin.grouped(new int[] {0, 1, 1});

        assertThat(topFace(skin).getRegions()).hasSize(2);
        assertThat(topFace(grouped).getRegions()).hasSize(1);
        assertThat(patchesOf(grouped, new SolidSkinLargestPatchBuilder(), 1)).hasSize(1);
        check(grouped);
    }

    @Test
    void given_aTurnedSolid_when_divided_then_itsRectanglesAreTurnedToo()
    {
        PolyhedralBoundedSolid solid = prism(0, 1, 0, 0, 4, 3, 1, 7, -3, 4);
        SolidSkin skin = new SolidSkin(solid, withAllFaces(solid, 0), TOLERANCE);

        assertThat(new SolidSkinGridPatchBuilder(1.0, 4.0, 0.1).build(skin))
            .allMatch(patch -> patch.getCorners().size() == 4);
        check(skin);
    }

    @Test
    void given_randomSolidsAndClaims_when_divided_then_theSkinIsValid()
    {
        Random random = new Random(20270101);
        int holes = 0;
        for ( int i = 0; i < FUZZ_COUNT; i++ ) {
            // 1. Arrange: cuts that do not touch make holes, and others make steps
            PolyhedralBoundedSolid solid = box(0, 0, 0, 10, 10, 1);
            boolean isSlanted = i % 3 == 0;
            for ( int j = 0; j < 4; j++ ) {
                double x = 0.25 + 0.5 * random.nextInt(18);
                double y = 2.5 * j + 0.5 * random.nextInt(2) + 0.25;
                double width = 0.5 + 0.5 * random.nextInt(4);
                double slant = isSlanted ? 0.3 * random.nextInt(3) : 0.0;
                solid = subtract(solid, prism(-1, 2, x, y, x + width, y, x + width + slant, y + 1.5, x + slant, y + 1.5));
            }
            ArrayList<SolidSurfaceClaim> claims = withAllFaces(solid, 0);
            int count = 1 + random.nextInt(5);
            for ( int j = 1; j <= count; j++ ) {
                double x = 0.25 * random.nextInt(36);
                double y = 0.25 * random.nextInt(36);
                double slant = isSlanted ? random.nextDouble() : 0.0;
                double width = 0.5 + random.nextInt(8);
                double depth = 0.5 + random.nextInt(8);
                claims.add(top(j, j, x, y, x + width, y + slant, x + width, y + depth + slant, x, y + depth));
            }

            // Action
            SolidSkin skin = new SolidSkin(solid, claims, TOLERANCE);

            // Assert
            holes += topFace(skin).getContours().size() - 1;
            check(skin);
        }
        assertThat(holes).isGreaterThan(FUZZ_COUNT);
    }
}
