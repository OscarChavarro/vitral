package vsdk.toolkit.environment.scene;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/PreparedSimpleSceneTest.cpp`;
each test method has the name of its cpp test.
*/
class PreparedSimpleSceneTest
{
    private static SimpleBody createBody(Geometry geometry, Vector3Dd position)
    {
        SimpleBody body = new SimpleBody();
        body.setGeometry(geometry);
        body.setPosition(position);
        body.setRotation(new Matrix4x4d());
        body.setRotationInverse(new Matrix4x4d());
        body.setMaterial(new SimpleMaterial());
        return body;
    }

    /** A grid of spheres and boxes, two of them at the same place */
    private static void fillScene(SimpleScene scene)
    {
        for ( int x = 0; x < 6; x++ ) {
            for ( int y = 0; y < 6; y++ ) {
                final Vector3Dd position = new Vector3Dd(3.0 * x, 3.0 * y, (x * 7 + y * 5) % 4);
                if ( (x + y) % 2 == 0 ) {
                    scene.addBody(createBody(new Sphere(1.0), position));
                }
                else {
                    scene.addBody(createBody(new Box(1.5, 1.5, 1.5), position));
                }
            }
        }
        scene.addBody(createBody(new Sphere(1.0), new Vector3Dd(0, 0, 0)));
    }

    @Test
    void given_everyIndexMethod_when_queryingRays_then_hitsAreTheSame()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        fillScene(scene);
        final PreparedSimpleScene linear = new PreparedSimpleScene(scene.getSimpleBodies());
        final PreparedSimpleScene tree =
            new PreparedSimpleScene(scene.getSimpleBodies(), SceneIndexMethod.WALD2007_BINNED_SAH);
        final PreparedSimpleScene grid =
            new PreparedSimpleScene(scene.getSimpleBodies(), SceneIndexMethod.VOXEL_GRID);
        RayQueryWorkspace workspace = new RayQueryWorkspace();
        RayHit candidate = new RayHit(RayHit.DETAIL_NONE, false);
        int hits = 0;

        for ( int i = 0; i < 40; i++ ) {
            for ( int j = 0; j < 40; j++ ) {
                final Ray ray =
                    new Ray(new Vector3Dd(7, 8, 20), new Vector3Dd(-9 + 0.45 * i, -9 + 0.45 * j, -19));
                RayHit a = new RayHit(RayHit.DETAIL_NONE, false);
                RayHit b = new RayHit(RayHit.DETAIL_NONE, false);
                RayHit c = new RayHit(RayHit.DETAIL_NONE, false);

                // Action
                final boolean foundA = linear.closestHit(ray, VSDK.EPSILON, a, candidate, workspace);
                final boolean foundB = tree.closestHit(ray, VSDK.EPSILON, b, candidate, workspace);
                final boolean foundC = grid.closestHit(ray, VSDK.EPSILON, c, candidate, workspace);

                // Assert
                expectEq(foundA, foundB);
                expectEq(foundA, foundC);
                if ( foundA ) {
                    hits++;
                    expectEq(a.getInstanceIndex(), b.getInstanceIndex());
                    expectEq(a.getHitDistance(), b.getHitDistance());
                    expectEq(a.getInstanceIndex(), c.getInstanceIndex());
                    expectEq(a.getHitDistance(), c.getHitDistance());
                }
                expectEq(linear.transmittance(ray, VSDK.EPSILON, 21.0, candidate, workspace, false),
                    tree.transmittance(ray, VSDK.EPSILON, 21.0, candidate, workspace, false));
            }
        }
        expectGt(hits, 400);
    }

    @Test
    void given_placedBody_when_resolvingItsHit_then_itHasObjectPointSideAndMaterial()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        scene.addBody(createBody(new Sphere(1.0), new Vector3Dd(50, 0, 0)));
        scene.addBody(createBody(new Sphere(2.0), new Vector3Dd(0, 0, 10)));
        final PreparedSimpleScene prepared = new PreparedSimpleScene(scene.getSimpleBodies());
        RayQueryWorkspace workspace = new RayQueryWorkspace();
        RayHit candidate = new RayHit(RayHit.DETAIL_NONE, false);
        RayHit first = new RayHit(RayHit.DETAIL_NONE, false);
        RayHit surface = new RayHit();
        final Ray ray = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));

        // Action
        final boolean found = prepared.closestHit(ray, VSDK.EPSILON, first, candidate, workspace);
        expectTrue(found);
        prepared.resolveSurface(ray.withT(first.getHitDistance()), first,
            RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, surface);

        // Assert
        expectEq(1, surface.getInstanceIndex());
        expectNear(8, surface.getPoint().z(), 1e-12);
        expectNear(-2, surface.getObjectPoint().z(), 1e-12);
        expectTrue(surface.isFrontFacing());
        expectEq(scene.getSimpleBodies().get(1).getMaterial(),
            prepared.getAppearance(surface.getMaterialIndex()).getMaterial());
    }

    @Test
    void given_modifiedBody_when_askingIfUpToDate_then_itIsNot()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        fillScene(scene);
        final PreparedSimpleScene prepared = new PreparedSimpleScene(scene.getSimpleBodies());

        // Action
        final boolean before = prepared.isUpToDate(scene.getSimpleBodies());
        scene.getSimpleBodies().get(3).setPosition(new Vector3Dd(1, 2, 3));
        final boolean after = prepared.isUpToDate(scene.getSimpleBodies());

        // Assert
        expectTrue(before);
        expectFalse(after);
    }
}
