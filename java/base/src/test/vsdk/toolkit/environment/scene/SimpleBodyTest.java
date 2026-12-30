package vsdk.toolkit.environment.scene;

import java.util.LinkedHashMap;
import java.util.Map;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.NormalMap;
import vsdk.toolkit.media.image.RGBImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/**
Placement and first hit of the bodies of a scene. The expected hits come from
applying the placement to the sphere or box by hand, and the same placement
given as position, rotation and scale or as an affine map must give the same.
*/
class SimpleBodyTest
{
    private static final double TOLERANCE = 1e-9;
    private static final Ray DOWN = new Ray(new Vector3Dd(0.5, 0, 10), new Vector3Dd(0, 0, -1));

    private static SimpleBody sphere()
    {
        SimpleBody body = new SimpleBody();
        body.setGeometry(new Sphere(1));
        return body;
    }

    private static void assertVector(Vector3Dd actual, Vector3Dd expected, String name)
    {
        assertThat(actual.subtract(expected).length())
            .as("%s: %s, expected %s", name, actual, expected).isLessThan(TOLERANCE);
    }

    /** Placements of the unit sphere, one for each path of the first hit. */
    private static Map<String, SimpleBody> placements()
    {
        Map<String, SimpleBody> bodies = new LinkedHashMap<>();
        bodies.put("identity", sphere());

        SimpleBody translated = sphere();
        translated.setPosition(new Vector3Dd(0.25, 0, 1));
        bodies.put("translation", translated);

        SimpleBody scaled = sphere();
        scaled.setScale(new Vector3Dd(2, 1, 3));
        bodies.put("scale", scaled);

        SimpleBody general = sphere();
        general.setScale(new Vector3Dd(3, 2, 1));
        general.setRotation(new Matrix4x4d().axisRotation(Math.PI / 2, 0, 1, 0));
        general.setPosition(new Vector3Dd(0.25, 0, 1));
        bodies.put("scale, rotation and translation", general);

        SimpleBody affine = sphere();
        affine.setAffinePlacement(Matrix4x4d.identityMatrix().withVal(0, 1, 0.5),
            Matrix4x4d.identityMatrix().withVal(0, 1, -0.5));
        bodies.put("shear", affine);
        return bodies;
    }

    @Test
    void given_everyKindOfPlacement_when_intersected_then_thePointIsOnThePlacedSurface()
    {
        for ( Map.Entry<String, SimpleBody> entry : placements().entrySet() ) {
            // 1. Arrange
            SimpleBody body = entry.getValue();
            String name = entry.getKey();
            RayHit hit = new RayHit(RayHit.DETAIL_ALL);

            // Action
            boolean found = body.doIntersectionFirstHit(DOWN, hit);

            // Assert
            assertThat(found).as(name).isTrue();
            Vector3Dd onTheRay = DOWN.getOrigin().add(
                DOWN.getDirection().multiply(hit.getRay().getT()));
            assertVector(hit.getPoint(), onTheRay, name);
            Vector3Dd local = body.getTransformationMatrix().inverse().multiply(hit.getPoint());
            assertThat(local.length()).as(name).isCloseTo(1, within(TOLERANCE));
            // The nearest of the two points, with the normal outwards
            assertThat(hit.getPoint().z()).as(name).isGreaterThan(body.getPosition().z());
            assertVector(hit.getNormal(), body.transformNormalToWorld(local), name);
            assertThat(hit.getNormal().length()).as(name).isCloseTo(1, within(TOLERANCE));
            assertThat(hit.getNormal().dotProduct(DOWN.getDirection())).as(name).isNegative();
            assertVector(body.transformPointToWorld(local), hit.getPoint(), name);
        }
    }

    @Test
    void given_everyKindOfPlacement_when_onlyTheDistanceIsAsked_then_isTheSameAsWithDetails()
    {
        for ( Map.Entry<String, SimpleBody> entry : placements().entrySet() ) {
            // 1. Arrange
            SimpleBody body = entry.getValue();
            String name = entry.getKey();
            RayHit detailed = new RayHit(RayHit.DETAIL_ALL);
            RayHit withRay = new RayHit(RayHit.DETAIL_NONE, true);
            RayHit distanceOnly = new RayHit(RayHit.DETAIL_NONE, false);

            // Action
            body.doIntersectionFirstHit(DOWN, detailed);
            boolean foundWithRay = body.doIntersectionFirstHit(DOWN, withRay);
            boolean foundDistance = body.doIntersectionFirstHit(DOWN, distanceOnly);
            boolean foundWithoutHit = body.doIntersectionFirstHit(DOWN, null);
            Ray ray = body.doIntersectionFirstHit(DOWN);

            // Assert
            double t = detailed.getRay().getT();
            assertThat(foundWithRay && foundDistance && foundWithoutHit).as(name).isTrue();
            assertThat(withRay.getRay().getT()).as(name).isCloseTo(t, within(TOLERANCE));
            assertThat(distanceOnly.getRay()).as(name).isNull();
            assertThat(distanceOnly.getHitDistance()).as(name).isCloseTo(t, within(TOLERANCE));
            assertThat(ray.getT()).as(name).isCloseTo(t, within(TOLERANCE));
        }
    }

    @Test
    void given_aRayThatMisses_when_intersected_then_thereIsNoHitAndTheRequestIsKept()
    {
        // 1. Arrange
        Ray away = new Ray(new Vector3Dd(50, 0, 10), new Vector3Dd(0, 0, -1));

        for ( Map.Entry<String, SimpleBody> entry : placements().entrySet() ) {
            SimpleBody body = entry.getValue();
            RayHit hit = new RayHit(RayHit.DETAIL_NORMAL);

            // Action
            boolean found = body.doIntersectionFirstHit(away, hit);
            boolean foundWithoutHit = body.doIntersectionFirstHit(away, null);
            boolean foundDistance =
                body.doIntersectionFirstHit(away, new RayHit(RayHit.DETAIL_NONE, false));
            Ray ray = body.doIntersectionFirstHit(away);

            // Assert
            assertThat(found || foundWithoutHit || foundDistance).as(entry.getKey()).isFalse();
            assertThat(ray).as(entry.getKey()).isNull();
            assertThat(hit.getRequiredDetailMask()).as(entry.getKey())
                .isEqualTo(RayHit.DETAIL_NORMAL);
            assertThat(hit.shouldStoreRay()).as(entry.getKey()).isTrue();
        }
    }

    @Test
    void given_aBodyWithoutGeometryOrFlat_when_queried_then_itIsNotThere()
    {
        // 1. Arrange
        SimpleBody empty = new SimpleBody();
        SimpleBody flat = sphere();
        flat.setScale(new Vector3Dd(1, 1, 0));
        RayHit untouched = new RayHit(RayHit.DETAIL_ALL);

        for ( SimpleBody body : new SimpleBody[] { empty, flat } ) {
            // Action
            boolean found = body.doIntersectionFirstHit(DOWN, new RayHit());
            int invisibility = body.computeQuantitativeInvisibility(
                new Vector3Dd(0, 0, 10), new Vector3Dd(0, 0, -10));
            body.doExtraInformation(DOWN, 1, untouched);
            body.doExtraInformation(DOWN, 1, null);

            // Assert
            assertThat(found).isFalse();
            assertThat(invisibility).isZero();
            assertThat(untouched.getMaterialIndex()).isEqualTo(-1);
            assertThat(untouched.getRay()).isNull();
        }
    }

    @Test
    void given_aPlacedBody_when_itHidesAPoint_then_theInvisibilityIsTheOneOfItsGeometry()
    {
        // 1. Arrange
        // Only the boundary representations count the surfaces that hide a point
        PolyhedralBoundedSolid box = new Box(2, 2, 2).exportToPolyhedralBoundedSolid();
        SimpleBody decomposed = new SimpleBody();
        decomposed.setGeometry(box);
        decomposed.setScale(new Vector3Dd(1, 1, 2));
        decomposed.setPosition(new Vector3Dd(20, 0, 0));
        SimpleBody affine = new SimpleBody();
        affine.setGeometry(box);
        affine.setAffinePlacement(decomposed.getAffinePlacement(),
            decomposed.getAffinePlacement().inverse());
        int alone = box.computeQuantitativeInvisibility(
            new Vector3Dd(0.1, 0.2, 5), new Vector3Dd(0.1, 0.2, -5));

        for ( SimpleBody body : new SimpleBody[] { decomposed, affine } ) {
            // Action
            int hidden = body.computeQuantitativeInvisibility(
                new Vector3Dd(20.1, 0.2, 10), new Vector3Dd(20.1, 0.2, -10));
            int visible = body.computeQuantitativeInvisibility(
                new Vector3Dd(0.1, 0.2, 10), new Vector3Dd(0.1, 0.2, -10));

            // Assert
            assertThat(alone).isPositive();
            assertThat(hidden).isEqualTo(alone);
            assertThat(visible).isZero();
        }
    }

    @Test
    void given_aHitWithoutRay_when_extraInformationIsAsked_then_givesTheAppearanceOfTheBody()
    {
        // 1. Arrange
        SimpleBody body = sphere();
        SimpleMaterial material = new SimpleMaterial();
        RGBImageUncompressed texture = new RGBImageUncompressed();
        NormalMap normalMap = new NormalMap();
        normalMap.init(2, 2);
        body.setMaterialReference(material);
        body.setTexture(texture);
        body.setNormalMap(normalMap);
        RayHit hit = new RayHit(RayHit.DETAIL_ALL);

        // Action
        body.doExtraInformation(DOWN, 1, hit);

        // Assert
        SurfaceAppearance appearance = body.getAppearance(hit.getMaterialIndex());
        assertThat(appearance.getMaterial()).isSameAs(material);
        assertThat(appearance.getTexture()).isSameAs(texture);
        assertThat(appearance.getNormalMap()).isSameAs(normalMap);
        assertThat(hit.getRay()).isNull();
    }

    @Test
    void given_anAppearance_when_set_then_isReturnedAndChangesTheVersion()
    {
        // 1. Arrange
        SimpleBody body = sphere();
        SimpleMaterial material = new SimpleMaterial();
        RGBImageUncompressed texture = new RGBImageUncompressed();
        NormalMap normalMap = new NormalMap();
        normalMap.init(3, 2);
        long before = body.getModificationVersion();

        // Action
        body.setMaterial(material);
        body.setTextureReference(texture);
        body.setNormalMapReference(normalMap);
        long after = body.getModificationVersion();
        RGBImageUncompressed encoded = body.getNormalMapRgb();
        body.setNormalMapReference(null);
        RGBImageUncompressed removedByReference = body.getNormalMapRgb();
        body.setNormalMap(normalMap);
        body.setNormalMap(null);

        // Assert
        assertThat(body.getMaterial()).isSameAs(material);
        assertThat(body.getSurfaceMaterial()).isSameAs(material);
        assertThat(body.getTexture()).isSameAs(texture);
        assertThat(after).isEqualTo(before + 3);
        assertThat(encoded.getXSize()).isEqualTo(3);
        assertThat(encoded.getYSize()).isEqualTo(2);
        assertThat(removedByReference).isNull();
        assertThat(body.getNormalMap()).isNull();
        assertThat(body.getNormalMapRgb()).isNull();
    }

    @Test
    void given_theInverseRotation_when_set_then_theRotationFollowsIt()
    {
        // 1. Arrange
        SimpleBody body = sphere();
        Matrix4x4d rotation = new Matrix4x4d().axisRotation(0.7, 1, 2, 3);

        // Action
        body.setRotationInverse(rotation.inverse());

        // Assert
        Vector3Dd p = new Vector3Dd(1, -2, 0.5);
        assertVector(body.getRotation().multiply(p), rotation.multiply(p), "rotation");
        assertVector(body.getRotationInverse().multiply(rotation.multiply(p)), p, "inverse");
        assertVector(body.getTransformationMatrix().multiply(p), rotation.multiply(p), "placement");
    }

    @Test
    void given_anAffinePlacement_when_decomposedEditionIsTried_then_failsUntilItIsReset()
    {
        // 1. Arrange
        SimpleBody body = sphere();
        Matrix4x4d shear = Matrix4x4d.identityMatrix().withVal(0, 1, 0.5);
        Matrix4x4d inverse = Matrix4x4d.identityMatrix().withVal(0, 1, -0.5);

        // Action
        AffinePlacementStatus rejected = body.setAffinePlacement(shear, shear);
        boolean decomposedAfterRejection = body.supportsDecomposedPlacement();
        AffinePlacementStatus accepted = body.setAffinePlacement(shear, inverse);
        boolean decomposedAfterPlacement = body.supportsDecomposedPlacement();

        // Assert
        assertThat(rejected).isNotEqualTo(AffinePlacementStatus.Valid);
        assertThat(decomposedAfterRejection).isTrue();
        assertThat(accepted).isEqualTo(AffinePlacementStatus.Valid);
        assertThat(decomposedAfterPlacement).isFalse();
        assertThatThrownBy(body::getRotation).isInstanceOf(IllegalStateException.class);
        assertThatThrownBy(body::getRotationInverse).isInstanceOf(IllegalStateException.class);
        assertThatThrownBy(body::getScale).isInstanceOf(IllegalStateException.class);
        assertThatThrownBy(() -> body.setRotation(shear)).isInstanceOf(IllegalStateException.class);
        assertThatThrownBy(() -> body.setRotationInverse(shear))
            .isInstanceOf(IllegalStateException.class);
        assertThatThrownBy(() -> body.setScale(new Vector3Dd(1, 1, 1)))
            .isInstanceOf(IllegalStateException.class);

        // Action
        body.resetAffinePlacement();

        // Assert
        assertThat(body.supportsDecomposedPlacement()).isTrue();
        assertVector(body.getScale(), new Vector3Dd(1, 1, 1), "scale");
        assertVector(body.getTransformationMatrix().multiply(new Vector3Dd(1, 2, 3)),
            new Vector3Dd(1, 2, 3), "placement");
    }

    @Test
    void given_anAffinePlacement_when_thePositionIsSet_then_onlyTheTranslationChanges()
    {
        // 1. Arrange
        SimpleBody body = sphere();
        body.setAffinePlacement(Matrix4x4d.identityMatrix().withVal(0, 1, 0.5),
            Matrix4x4d.identityMatrix().withVal(0, 1, -0.5));

        // Action
        body.setPosition(new Vector3Dd(4, 5, 6));

        // Assert
        assertVector(body.getPosition(), new Vector3Dd(4, 5, 6), "position");
        assertVector(body.getTransformationMatrix().multiply(new Vector3Dd(0, 1, 0)),
            new Vector3Dd(4.5, 6, 6), "placement");
        assertThatThrownBy(() -> body.setPosition(new Vector3Dd(Double.NaN, 0, 0)))
            .isInstanceOf(IllegalStateException.class);
        assertVector(body.getPosition(), new Vector3Dd(4, 5, 6), "position after the failure");
    }

    @Test
    void given_wrongDecomposedPlacements_when_queried_then_theirStatusIsReported()
    {
        // 1. Arrange
        Matrix4x4d[] forward = { null };
        Matrix4x4d[] inverse = { null };
        SimpleBody infinite = sphere();
        infinite.setPosition(new Vector3Dd(0, Double.POSITIVE_INFINITY, 0));
        SimpleBody flat = sphere();
        flat.setScale(new Vector3Dd(0, 1, 1));
        SimpleBody almostFlat = sphere();
        almostFlat.setScale(new Vector3Dd(1e-20, 1, 1));
        SimpleBody notARotation = sphere();
        notARotation.setRotation(Matrix4x4d.identityMatrix().withVal(0, 1, 0.5));

        // Action
        AffinePlacementStatus infiniteStatus = infinite.queryAffinePlacement(forward, inverse);
        AffinePlacementStatus flatStatus = flat.queryAffinePlacement(forward, inverse);
        AffinePlacementStatus almostFlatStatus = almostFlat.queryAffinePlacement(forward, inverse);
        AffinePlacementStatus shearStatus = notARotation.queryAffinePlacement(forward, inverse);

        // Assert
        assertThat(infiniteStatus).isEqualTo(AffinePlacementStatus.Invalid);
        assertThat(flatStatus).isEqualTo(AffinePlacementStatus.Invalid);
        assertThat(almostFlatStatus).isEqualTo(AffinePlacementStatus.Indeterminate);
        assertThat(shearStatus).isEqualTo(AffinePlacementStatus.Indeterminate);
        assertThat(forward[0]).isNull();
        assertThat(inverse[0]).isNull();
    }
}
