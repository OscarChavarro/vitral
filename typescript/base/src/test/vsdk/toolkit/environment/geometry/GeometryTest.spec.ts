// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/GeometryTest.cpp
import { describe, it } from "vitest";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectGe,
    expectNe,
    expectNear,
    expectTrue,
} from "../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Double } from "java/lang/Double.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { GeometryQueryWorkspace } from "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.js";
import { GeometryWorkspaceTestWorker } from "./GeometryWorkspaceTestWorker.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossing } from "vsdk/toolkit/environment/geometry/element/RayCrossing.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayCrossingTestCollector } from "./element/RayCrossingTestCollector.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RayInstanceStep } from "vsdk/toolkit/environment/geometry/element/RayInstanceStep.js";
import { RaySolidBoundary } from "vsdk/toolkit/environment/geometry/element/RaySolidBoundary.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Torus } from "vsdk/toolkit/environment/geometry/volume/Torus.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("GeometryTest", () => {
    it("DistinguishesUnsupportedMissAndInvalidInput", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const geometry = sphere;
        let ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const workspace = new GeometryQueryWorkspace();
        const hit = workspace.hitResult();
        hit.reset(RayHit.DETAIL_POINT);
        const firstBoundary = new RayBoundary();
        const unsupported = new Torus(2, 1);

        // Action
        const firstHitStatus = geometry.queryFirstHit(ray, new RayCrossingQuery(1.25, 2), hit, firstBoundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, firstHitStatus);
        expectEq(sphere, firstBoundary.getGeometry());
        expectDoubleEq(2, firstBoundary.getT());
        expectFalse(firstBoundary.isNormalReversed());
        expectDoubleEq(2, hit.getHitDistance());
        expectDoubleEq(1, hit.getPoint().x());
        expectTrue(hit.isDetailAvailabilityKnown());
        expectEq(RayHit.DETAIL_POINT, hit.getAvailableDetailMask());

        // Action
        const secondHitStatus = geometry.queryFirstHit(ray, new RayCrossingQuery(1.25, 1.75), hit, firstBoundary);

        // Assert
        expectEq(RayFirstHitStatus.Miss, secondHitStatus);
        expectEq(null, firstBoundary.getGeometry());
        expectFalse(hit.hasHitDistance());

        // Action
        const thirdHitStatus = geometry.queryFirstHit(ray, new RayCrossingQuery(2, 1), hit);
        ray = ray.withDirection(new Vector3Dd(0, 0, 0));
        const fourthHitStatus = geometry.queryFirstHit(ray, new RayCrossingQuery(0, 3), hit);
        ray = ray.withDirection(new Vector3Dd(1e300, 0, 0));
        const fifthHitStatus = geometry.queryFirstHit(ray, new RayCrossingQuery(0, 3), hit);
        const unsupportedHitStatus = unsupported.queryFirstHit(ray, new RayCrossingQuery(0, 3), hit);

        // Assert
        expectEq(RayFirstHitStatus.InvalidInput, thirdHitStatus);
        expectEq(RayFirstHitStatus.InvalidInput, fourthHitStatus);
        expectEq(RayFirstHitStatus.Indeterminate, fifthHitStatus);
        expectEq(RayFirstHitStatus.Unsupported, unsupportedHitStatus);
    });

    it("WorkspaceAndExtensibleProvenanceAreIndependent", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const instance = new SimpleBody();
        instance.setGeometryReference(sphere);
        const workspace = new GeometryQueryWorkspace();
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const forward = new Matrix4x4d().translation(1, 2, 3);
        const inverse = new Matrix4x4d().translation(-1, -2, -3);
        const recovered = new RayInstanceStep();

        // Action
        const solidStatus = sphere.classifyRay(ray, new RayCrossingQuery(0, 3), workspace.solidResult());

        // Assert
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(2, workspace.solidResult().getBoundaries().size());

        // Action
        const boundary = workspace.solidResult().getBoundaries().get(0);

        // Assert
        expectEq(sphere, boundary.getGeometry());
        expectEq(-1, boundary.getProvenance().getSurfaceIndex());

        // Action
        const isFirstIndexAccepted = boundary.getProvenance().setSurfaceIndex(7);
        const isSecondIndexAccepted = boundary.getProvenance().setSurfaceIndex(-2);
        boundary.setNormalReversed(true);
        const step = new RayInstanceStep(instance, forward, inverse);

        // Assert
        expectTrue(isFirstIndexAccepted);
        expectFalse(isSecondIndexAccepted);

        // Action / Assert
        for (let i = 0; i < 32; i++) expectTrue(boundary.appendInstance(step));

        // Action
        const isAppended = boundary.appendInstance(new RayInstanceStep());
        const copied = new RaySolidBoundary(boundary);

        // Assert
        expectFalse(isAppended);
        expectEq(32, boundary.getInstanceCount());

        // Action
        boundary.clearInstances();
        const firstInstance = copied.getInstance(31, recovered);

        // Assert
        expectEq(7, boundary.getProvenance().getSurfaceIndex());
        expectEq(32, copied.getInstanceCount());
        expectEq(7, copied.getProvenance().getSurfaceIndex());
        expectTrue(copied.isNormalReversed());
        expectTrue(firstInstance);
        expectEq(instance, recovered.getInstance());
        expectDoubleEq(1, recovered.getChildToParent().multiply(new Vector3Dd()).x());
        expectDoubleEq(
            0,
            recovered.getParentToChild().multiply(recovered.getChildToParent().multiply(new Vector3Dd())).x(),
        );

        // Action
        const secondInstance = copied.getInstance(32, recovered);
        workspace.clear();

        // Assert
        expectFalse(secondInstance);
        expectTrue(workspace.solidResult().getBoundaries().isEmpty());
        expectEq(GeometryBounds.Kind.Unsupported, workspace.boundsResult().getKind());
        expectFalse(workspace.hitResult().hasHitDistance());
        expectEq(32, copied.getInstanceCount());
    });

    it("SceneInstancePreservesAffineParameterAndProvenance", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setPosition(new Vector3Dd(10, 0, 0));
        body.setScale(new Vector3Dd(-2, 3, 1));
        const ray = Ray.fromAffine(new Vector3Dd(4, 0, 0), new Vector3Dd(2, 0, 0));
        const workspace = new GeometryQueryWorkspace();
        const step = new RayInstanceStep();
        const worldPoint = ray.getOrigin().add(ray.getDirection().multiply(2));

        // Action
        const firstSolidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());

        // Assert
        expectEq(RaySolidQueryStatus.Supported, firstSolidStatus);
        expectEq(2, workspace.solidResult().getBoundaries().size());
        expectDoubleEq(2, workspace.solidResult().getBoundaries().get(0)!.getT());
        expectDoubleEq(4, workspace.solidResult().getBoundaries().get(1)!.getT());
        expectEq(sphere, workspace.solidResult().getBoundaries().get(0)!.getGeometry());

        // Action
        const instance = workspace.solidResult().getBoundaries().get(0)!.getInstance(0, step);
        const localPoint = step.getParentToChild().multiply(worldPoint);
        body.setScale(new Vector3Dd(0, 3, 1));
        const secondSolidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());

        // Assert
        expectTrue(instance);
        expectEq(body, step.getInstance());
        expectDoubleEq(1, localPoint.x());
        expectDoubleEq(worldPoint.x(), step.getChildToParent().multiply(localPoint).x());
        expectEq(RaySolidQueryStatus.InvalidInput, secondSolidStatus);
        expectTrue(workspace.solidResult().getBoundaries().isEmpty());
    });

    it("PointContainmentSeparatesBoundaryAndUnsupported", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const geometry = sphere;
        const tiny = new Sphere(1e-300);
        const unsupported = new Torus(2, 1);

        // Action
        const firstContainment = geometry.classifyPoint(new Vector3Dd(0, 0, 0), 0);
        const secondContainment = geometry.classifyPoint(new Vector3Dd(1, 0, 0), 0);
        const thirdContainment = geometry.classifyPoint(new Vector3Dd(1.01, 0, 0), 0.02);
        const fourthContainment = geometry.classifyPoint(new Vector3Dd(2, 0, 0), 0);
        const fifthContainment = geometry.classifyPoint(new Vector3Dd(), -1);
        const sixthContainment = geometry.classifyPoint(new Vector3Dd(), Double.NaN);
        const seventhContainment = geometry.classifyPoint(new Vector3Dd(1e300, 0, 0), 0);
        const tinyContainment = tiny.classifyPoint(new Vector3Dd(2e-300, 0, 0), 0);
        const unsupportedContainment = unsupported.classifyPoint(new Vector3Dd(), 0);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.InvalidInput, fifthContainment);
        expectEq(GeometryContainment.InvalidInput, sixthContainment);
        expectEq(GeometryContainment.Indeterminate, seventhContainment);
        expectEq(GeometryContainment.Indeterminate, tinyContainment);
        expectEq(GeometryContainment.Unsupported, unsupportedContainment);
    });

    it("CrossingFailuresAreNotReportedAsMisses", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const crossings = new RayCrossingTestCollector();
        let ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(0, 0, 0));

        // Action
        const firstSupport = sphere.emitRayCrossings(ray, new RayCrossingQuery(0, 3), crossings);
        ray = ray.withDirection(new Vector3Dd(1e300, 0, 0));
        const secondSupport = sphere.emitRayCrossings(ray, new RayCrossingQuery(0, 3), crossings);

        // Assert
        expectEq(RayCrossingSupport.InvalidInput, firstSupport);
        expectEq(RayCrossingSupport.Indeterminate, secondSupport);
        expectTrue(crossings.roots.isEmpty());
    });

    it("ShearRoundTripPreservesTheRayParameter", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const shear = Matrix4x4d.identityMatrix().withVal(0, 1, 0.5);
        const inverse = Matrix4x4d.identityMatrix().withVal(0, 1, -0.5);
        const local = Ray.fromAffine(new Vector3Dd(-3, 0.5, 0), new Vector3Dd(2, 0, 0));
        const world = Ray.fromAffine(
            shear.multiply(local.getOrigin()),
            shear.withoutTranslation().multiply(local.getDirection()),
        );
        const recovered = Ray.fromAffine(
            inverse.multiply(world.getOrigin()),
            inverse.withoutTranslation().multiply(world.getDirection()),
        );
        const localHit = new RayHit(RayHit.DETAIL_POINT, false);
        const recoveredHit = new RayHit(RayHit.DETAIL_POINT, false);

        // Action
        const localHitStatus = sphere.queryFirstHit(local, new RayCrossingQuery(0, 4), localHit);
        const recoveredHitStatus = sphere.queryFirstHit(recovered, new RayCrossingQuery(0, 4), recoveredHit);

        // Assert
        const expected = shear.multiply(localHit.getPoint());
        const worldAtT = world.getOrigin().add(world.getDirection().multiply(recoveredHit.getHitDistance()));
        expectEq(RayFirstHitStatus.Hit, localHitStatus);
        expectEq(RayFirstHitStatus.Hit, recoveredHitStatus);
        expectDoubleEq(localHit.getHitDistance(), recoveredHit.getHitDistance());
        expectDoubleEq(expected.x(), worldAtT.x());
        expectDoubleEq(expected.y(), worldAtT.y());
    });

    it("SurfaceEventsUseTheSameExtensibleProvenanceModel", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        const event = new RayCrossing(1, sphere, RayCrossingKind.Entering);
        const step = new RayInstanceStep(body, new Matrix4x4d(), new Matrix4x4d());
        const restored = new RayInstanceStep();

        // Action
        const isIndexAccepted = event.getProvenance().setSurfaceIndex(3);
        const isAppended = event.getProvenance().appendInstance(step);
        event.setNormalReversed(true);
        const copy = new RayCrossing(event);

        // Assert
        expectTrue(isIndexAccepted);
        expectTrue(isAppended);
        expectTrue(copy.isNormalReversed());

        // Action
        event.getProvenance().clear();
        const instance = copy.getProvenance().getInstance(0, restored);

        // Assert
        expectEq(-1, event.getProvenance().getSurfaceIndex());
        expectEq(3, copy.getProvenance().getSurfaceIndex());
        expectEq(1, copy.getProvenance().getInstanceCount());
        expectTrue(instance);
        expectEq(body, restored.getInstance());
    });

    it("SeparateWorkerWorkspacesCanRunConcurrently", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const first = new GeometryWorkspaceTestWorker(sphere);
        const second = new GeometryWorkspaceTestWorker(sphere);

        // Action
        // JavaScript has no shared-memory threads for this object graph; the two
        // workers run one after the other, each with its own workspace.
        first.run();
        second.run();

        // Assert
        expectTrue(first.passed());
        expectTrue(second.passed());
        expectNe(null, first.boundaryStorage());
        expectNe(null, second.boundaryStorage());
        expectNe(first.boundaryStorage(), second.boundaryStorage());
    });

    it("NestedWorkspaceScratchIsStableAndRequiresLifoRelease", () => {
        // 1. Arrange
        const workspace = new GeometryQueryWorkspace();
        const acquired = new ArrayList<RaySolidClassification>();

        for (let i = 0; i < 32; i++) {
            // Action
            const slot = workspace.acquireSolidScratch();
            slot!.getInsideSegments().add(true);
            acquired.add(slot!);

            // Assert
            expectNe(null, slot);
        }

        // Action
        const isFirstReleased = workspace.releaseSolidScratch(acquired.get(0)!);

        // Assert
        expectFalse(isFirstReleased);
        expectTrue(acquired.get(0)!.getInsideSegments().get(0));

        // Action / Assert
        for (let i = 31; i >= 0; i--) expectTrue(workspace.releaseSolidScratch(acquired.get(i)!));

        // Action
        const reused = workspace.acquireSolidScratch();

        // Assert
        expectEq(acquired.get(0)!, reused);
        expectTrue(reused!.getInsideSegments().isEmpty());

        // Action
        workspace.clear();
        const isReusedReleased = workspace.releaseSolidScratch(reused);
        const scratch = workspace.acquireSolidScratch();

        // Assert
        expectFalse(isReusedReleased);
        expectEq(reused, scratch);
    });

    it("SceneContainmentHasExplicitWorldTolerancePolicy", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setPosition(new Vector3Dd(10, 0, 0));
        body.setScale(new Vector3Dd(-2, 3, 1));
        const workspace = new GeometryQueryWorkspace();
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));

        // Action
        const firstContainment = body.classifyPoint(new Vector3Dd(10, 0, 0), 0);
        const secondContainment = body.classifyPoint(new Vector3Dd(8, 0, 0), 0);
        const thirdContainment = body.classifyPoint(new Vector3Dd(8.05, 0, 0), 0.1);
        body.setScale(new Vector3Dd(-2, -2, -2));
        const fourthContainment = body.classifyPoint(new Vector3Dd(7.95, 0, 0), 0.1);
        const fifthContainment = body.classifyPoint(new Vector3Dd(), -1);
        body.setScale(new Vector3Dd(0, 2, 2));
        const sixthContainment = body.classifyPoint(new Vector3Dd(), 0);
        body.setScale(new Vector3Dd(1e-12, 2, 2));
        const seventhContainment = body.classifyPoint(new Vector3Dd(), 0);
        const firstSolidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());
        body.setScale(new Vector3Dd(Double.POSITIVE_INFINITY, 2, 2));
        const eighthContainment = body.classifyPoint(new Vector3Dd(), 0);
        const secondSolidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());
        body.setScale(new Vector3Dd(1, 1, 1));
        body.setRotation(Matrix4x4d.identityMatrix().withVal(0, 0, 0));
        const ninthContainment = body.classifyPoint(new Vector3Dd(), 0);
        const thirdSolidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());
        body.setRotation(Matrix4x4d.identityMatrix().withVal(0, 1, 0.5));
        const tenthContainment = body.classifyPoint(new Vector3Dd(), 0);
        const fourthSolidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());
        body.setRotation(new Matrix4x4d());
        body.setPosition(new Vector3Dd(Double.POSITIVE_INFINITY, 0, 0));
        const eleventhContainment = body.classifyPoint(new Vector3Dd(), 0);
        const fifthSolidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());
        body.setPosition(new Vector3Dd(1e308, 0, 0));
        body.setScale(new Vector3Dd(1e-5, 1, 1));
        const twelfthContainment = body.classifyPoint(new Vector3Dd(), 0);
        const sixthSolidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(GeometryContainment.InvalidInput, fifthContainment);
        expectEq(GeometryContainment.InvalidInput, sixthContainment);
        expectEq(GeometryContainment.Indeterminate, seventhContainment);
        expectEq(RaySolidQueryStatus.Indeterminate, firstSolidStatus);
        expectEq(GeometryContainment.InvalidInput, eighthContainment);
        expectEq(RaySolidQueryStatus.InvalidInput, secondSolidStatus);
        expectEq(GeometryContainment.Indeterminate, ninthContainment);
        expectEq(RaySolidQueryStatus.Indeterminate, thirdSolidStatus);
        expectEq(GeometryContainment.Indeterminate, tenthContainment);
        expectEq(RaySolidQueryStatus.Indeterminate, fourthSolidStatus);
        expectEq(GeometryContainment.InvalidInput, eleventhContainment);
        expectEq(RaySolidQueryStatus.InvalidInput, fifthSolidStatus);
        expectEq(GeometryContainment.Indeterminate, twelfthContainment);
        expectEq(RaySolidQueryStatus.Indeterminate, sixthSolidStatus);
    });

    it("EllipsoidUsesWorldSpaceToleranceOnMultipleAxes", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ellipsoid = new SimpleBody();
        ellipsoid.setGeometryReference(sphere);
        ellipsoid.setPosition(new Vector3Dd(10, 0, 0));
        ellipsoid.setScale(new Vector3Dd(3, 2, 1));
        const tolerance = 0.1;

        // Action
        const firstContainment = ellipsoid.classifyPoint(new Vector3Dd(10, 0, 0), tolerance);
        const secondContainment = ellipsoid.classifyPoint(new Vector3Dd(12.95, 0, 0), tolerance);
        const thirdContainment = ellipsoid.classifyPoint(new Vector3Dd(12.8, 0, 0), tolerance);
        const fourthContainment = ellipsoid.classifyPoint(new Vector3Dd(13.05, 0, 0), tolerance);
        const fifthContainment = ellipsoid.classifyPoint(new Vector3Dd(13.2, 0, 0), tolerance);
        const sixthContainment = ellipsoid.classifyPoint(new Vector3Dd(10, 0, 0.95), tolerance);
        const seventhContainment = ellipsoid.classifyPoint(new Vector3Dd(10, 0, 0.8), tolerance);
        const eighthContainment = ellipsoid.classifyPoint(new Vector3Dd(10, 0, 1.05), tolerance);
        const ninthContainment = ellipsoid.classifyPoint(new Vector3Dd(10, 0, 1.2), tolerance);
        const tenthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(10, 0, 0), tolerance);
        const eleventhContainment = ellipsoid.classifyPointCertified(new Vector3Dd(12.95, 0, 0), tolerance);
        const twelfthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(12.8, 0, 0), tolerance);
        const thirteenthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(13.05, 0, 0), tolerance);
        const fourteenthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(13.2, 0, 0), tolerance);
        const fifteenthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(10, 0, 0.95), tolerance);
        const sixteenthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(10, 0, 0.8), tolerance);
        const seventeenthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(10, 0, 1.05), tolerance);
        const eighteenthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(10, 0, 1.2), tolerance);
        const nineteenthContainment = ellipsoid.classifyPoint(new Vector3Dd(13.1, 0, 0), tolerance);
        ellipsoid.setScale(new Vector3Dd(-3, 2, 1));
        const twentiethContainment = ellipsoid.classifyPoint(new Vector3Dd(13.05, 0, 0), tolerance);
        const twentyFirstContainment = ellipsoid.classifyPoint(new Vector3Dd(13.2, 0, 0), tolerance);
        ellipsoid.setScale(new Vector3Dd(0, 2, 1));
        const twentySecondContainment = ellipsoid.classifyPoint(new Vector3Dd(10, 0, 0), tolerance);
        ellipsoid.setScale(new Vector3Dd(1e-12, 2, 1));
        const twentyThirdContainment = ellipsoid.classifyPoint(new Vector3Dd(10, 0, 0), tolerance);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Inside, thirdContainment);
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(GeometryContainment.Outside, fifthContainment);
        expectEq(GeometryContainment.Boundary, sixthContainment);
        expectEq(GeometryContainment.Inside, seventhContainment);
        expectEq(GeometryContainment.Boundary, eighthContainment);
        expectEq(GeometryContainment.Outside, ninthContainment);
        expectEq(GeometryContainment.Inside, tenthContainment);
        expectEq(GeometryContainment.Boundary, eleventhContainment);
        expectEq(GeometryContainment.Inside, twelfthContainment);
        expectEq(GeometryContainment.Boundary, thirteenthContainment);
        expectEq(GeometryContainment.Outside, fourteenthContainment);
        expectEq(GeometryContainment.Boundary, fifteenthContainment);
        expectEq(GeometryContainment.Inside, sixteenthContainment);
        expectEq(GeometryContainment.Boundary, seventeenthContainment);
        expectEq(GeometryContainment.Outside, eighteenthContainment);
        // Exactly on the tolerance threshold, floating point comparisons must not
        // silently force either boundary or outside when the certificate is unsure.
        expectEq(GeometryContainment.Indeterminate, nineteenthContainment);
        expectEq(GeometryContainment.Boundary, twentiethContainment);
        expectEq(GeometryContainment.Outside, twentyFirstContainment);
        expectEq(GeometryContainment.InvalidInput, twentySecondContainment);
        expectEq(GeometryContainment.Indeterminate, twentyThirdContainment);
    });

    it("ShearedEllipsoidUsesWorldSpaceNormalDistance", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ellipsoid = new SimpleBody();
        ellipsoid.setGeometryReference(sphere);
        const forward = new Matrix4x4d()
            .translation(3, 0, 0)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 1, 0.5))
            .multiply(new Matrix4x4d().scale(2, 1, 1));
        const inverse = new Matrix4x4d()
            .scale(0.5, 1, 1)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 1, -0.5))
            .multiply(new Matrix4x4d().translation(-3, 0, 0));
        const placementStatus = ellipsoid.setAffinePlacement(forward, inverse);

        // Action
        const firstContainment = ellipsoid.classifyPoint(new Vector3Dd(3.5, 1.05, 0), 0.1);
        const secondContainment = ellipsoid.classifyPoint(new Vector3Dd(3.5, 1.2, 0), 0.1);
        const thirdContainment = ellipsoid.classifyPoint(new Vector3Dd(3.5, 0.95, 0), 0.1);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        // At the transformed local point (0, 1, 0), the world normal is (0, 1, 0).
        expectEq(GeometryContainment.Boundary, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
    });

    it("EllipsoidObliqueNormalUsesAWorldSpaceWitness", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ellipsoid = new SimpleBody();
        ellipsoid.setGeometryReference(sphere);
        ellipsoid.setScale(new Vector3Dd(3, 2, 1));
        // (1.8, 1.6, 0) lies on the surface; (1, 2, 0)/sqrt(5) is its
        // outward unit normal. Both offsets have an explicit surface witness.
        const nx = 1.0 / Math.sqrt(5.0);
        const ny = 2.0 * nx;

        // Action
        const firstContainment = ellipsoid.classifyPoint(new Vector3Dd(1.8 + 0.095 * nx, 1.6 + 0.095 * ny, 0), 0.1);
        const secondContainment = ellipsoid.classifyPoint(new Vector3Dd(1.8 - 0.095 * nx, 1.6 - 0.095 * ny, 0), 0.1);
        const thirdContainment = ellipsoid.classifyPoint(new Vector3Dd(1.8 + 0.101 * nx, 1.6 + 0.101 * ny, 0), 0.1);

        // Assert
        expectEq(GeometryContainment.Boundary, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
    });

    it("EllipsoidInteriorNearToleranceIsNotBoundary", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setScale(new Vector3Dd(3, 2, 1));

        // Action
        const firstContainment = body.classifyPointCertified(new Vector3Dd(2.8, 0, 0), 0.19);
        const secondContainment = body.classifyPoint(new Vector3Dd(2.8, 0, 0), 0.19);

        // Assert
        // For x > 3 - 1/3 the nearest surface point lies at (3,0,0),
        // so this interior point is 0.2 world units from the surface.
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
    });

    it("EllipsoidCenterCanReachBoundaryWithPositiveTolerance", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setScale(new Vector3Dd(3, 2, 1));

        // Action
        const firstContainment = body.classifyPoint(new Vector3Dd(), 0.9);
        const secondContainment = body.classifyPointCertified(new Vector3Dd(), 1.1);
        const thirdContainment = body.classifyPoint(new Vector3Dd(), 1.1);
        const fourthContainment = body.classifyPointCertified(new Vector3Dd(), 1.0);
        const fifthContainment = body.classifyPoint(new Vector3Dd(), 1.0);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Indeterminate, fourthContainment);
        expectEq(GeometryContainment.Indeterminate, fifthContainment);
    });

    it("ExtremeAffineEllipsoidCertifiesBoundaryWhenPossible", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const forward = new Matrix4x4d().scale(1e-12, 1, 1);
        const inverse = new Matrix4x4d().scale(1e12, 1, 1);
        const placementStatus = body.setAffinePlacement(forward, inverse);

        // Action
        const firstContainment = body.classifyPoint(new Vector3Dd(), 1e-15);
        const secondContainment = body.classifyPointCertified(new Vector3Dd(1.05e-12, 0, 0), 1e-13);
        const thirdContainment = body.classifyPoint(new Vector3Dd(1.05e-12, 0, 0), 1e-13);
        const fourthContainment = body.classifyPoint(new Vector3Dd(), 0);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Inside, fourthContainment);
    });

    it("AffineEllipsoidAgreesWithIndependentSurfaceGrid", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const forward = Matrix4x4d.identityMatrix().withVal(0, 0, 2).withVal(0, 1, 0.5);
        const inverse = Matrix4x4d.identityMatrix().withVal(0, 0, 0.5).withVal(0, 1, -0.25);
        const points = [
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(1.1, 0.2, 0.1),
            new Vector3Dd(2.4, 0.3, 0.2),
            new Vector3Dd(-1.8, 0.9, 0.4),
            new Vector3Dd(0.5, -0.3, 1.4),
        ];
        let definite = 0;

        // Action
        const placementStatus = body.setAffinePlacement(forward, inverse);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);

        // Action / Assert
        for (let index = 0; index < 5; ++index) {
            let sampled = Double.MAX_VALUE;
            for (let latitude = 0; latitude <= 180; ++latitude) {
                const theta = (Math.PI * latitude) / 180;
                for (let longitude = 0; longitude < 360; ++longitude) {
                    const phi = (2 * Math.PI * longitude) / 360;
                    const u = new Vector3Dd(
                        Math.sin(theta) * Math.cos(phi),
                        Math.sin(theta) * Math.sin(phi),
                        Math.cos(theta),
                    );
                    const distance = forward.multiply(u).subtract(points[index]).length();
                    if (distance < sampled) sampled = distance;
                }
            }
            // Every surface point is within 0.05 world units of a grid point:
            // ||A||_F < 2.6, and the sum of half angular steps is pi/180.
            const errorBound = 0.05;
            const nearResult = body.classifyPoint(points[index], sampled + errorBound);
            expectTrue(nearResult === GeometryContainment.Boundary || nearResult === GeometryContainment.Indeterminate);
            if (nearResult === GeometryContainment.Boundary) ++definite;
            if (sampled > 2 * errorBound) {
                const side = body.classifyPoint(points[index], 0);
                const farResult = body.classifyPoint(points[index], sampled - 2 * errorBound);
                expectTrue(farResult === side || farResult === GeometryContainment.Indeterminate);
                if (farResult === side) ++definite;
            }
        }

        // Assert
        expectGe(definite, 5);
    });

    it("SurfaceGridChecksReflectionsShearAndScaleRanges", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const inverseRotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, 1)
            .withVal(1, 0, -1)
            .withVal(1, 1, 0);
        const shear = Matrix4x4d.identityMatrix().withVal(0, 1, 0.5).withVal(1, 2, -0.3);
        const inverseShear = Matrix4x4d.identityMatrix().withVal(0, 1, -0.5).withVal(1, 2, 0.3).withVal(0, 2, -0.15);
        const localPoints = [
            new Vector3Dd(),
            new Vector3Dd(0.6, 0.2, 0.1),
            new Vector3Dd(1.2, 0.4, 0.3),
            new Vector3Dd(-0.8, 0.9, 0.4),
            new Vector3Dd(0.2, -0.4, 1.4),
        ];
        const scales = [0.01, 1, 100];
        let definite = 0;

        // Action / Assert
        for (let mode = 0; mode < 3; ++mode) {
            const factor = scales[mode];
            const forward = new Matrix4x4d()
                .translation(4, -3, 2)
                .multiply(rotation)
                .multiply(shear)
                .multiply(new Matrix4x4d().scale(-2 * factor, factor, 0.7 * factor));
            const inverse = new Matrix4x4d()
                .scale(-0.5 / factor, 1 / factor, 1 / (0.7 * factor))
                .multiply(inverseShear)
                .multiply(inverseRotation)
                .multiply(new Matrix4x4d().translation(-4, 3, -2));
            expectEq(AffinePlacementStatus.Valid, body.setAffinePlacement(forward, inverse));
            // ||A||_F < 3*factor; angular grid half-step sum is pi/180.
            const errorBound = 0.055 * factor;
            for (let index = 0; index < 5; ++index) {
                const point = forward.multiply(localPoints[index]);
                let sampled = Double.MAX_VALUE;
                for (let latitude = 0; latitude <= 180; ++latitude) {
                    const theta = (Math.PI * latitude) / 180;
                    for (let longitude = 0; longitude < 360; ++longitude) {
                        const phi = (2 * Math.PI * longitude) / 360;
                        const unit = new Vector3Dd(
                            Math.sin(theta) * Math.cos(phi),
                            Math.sin(theta) * Math.sin(phi),
                            Math.cos(theta),
                        );
                        const distance = forward.multiply(unit).subtract(point).length();
                        if (distance < sampled) sampled = distance;
                    }
                }
                const nearResult = body.classifyPoint(point, sampled + errorBound);
                expectTrue(
                    nearResult === GeometryContainment.Boundary || nearResult === GeometryContainment.Indeterminate,
                );
                if (nearResult === GeometryContainment.Boundary) ++definite;
                if (sampled > 2 * errorBound) {
                    const side =
                        localPoints[index].dotProduct(localPoints[index]) < 1
                            ? GeometryContainment.Inside
                            : GeometryContainment.Outside;
                    const farResult = body.classifyPoint(point, sampled - 2 * errorBound);
                    expectTrue(farResult === side || farResult === GeometryContainment.Indeterminate);
                    if (farResult === side) ++definite;
                }
            }
        }

        // Assert
        expectGe(definite, 15);
    });

    it("ShearedEllipsoidObliqueNormalHasWorldDistance", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const forward = Matrix4x4d.identityMatrix().withVal(0, 0, 2).withVal(0, 1, 0.5);
        const inverse = Matrix4x4d.identityMatrix().withVal(0, 0, 0.5).withVal(0, 1, -0.25);
        const placementStatus = body.setAffinePlacement(forward, inverse);
        // The transformed point of (0.6, 0.8, 0) has normal proportional to (0.3, 0.65, 0).
        const length = Math.sqrt(0.3 * 0.3 + 0.65 * 0.65);
        const nx = 0.3 / length;
        const ny = 0.65 / length;

        // Action
        const firstContainment = body.classifyPoint(new Vector3Dd(1.6 + 0.09 * nx, 0.8 + 0.09 * ny, 0), 0.1);
        const secondContainment = body.classifyPoint(new Vector3Dd(1.6 - 0.09 * nx, 0.8 - 0.09 * ny, 0), 0.1);
        const thirdContainment = body.classifyPoint(new Vector3Dd(1.6 + 0.11 * nx, 0.8 + 0.11 * ny, 0), 0.1);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectEq(GeometryContainment.Boundary, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
    });

    it("ExteriorNearBandUsesImprovedSupportingPlane", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const forward = Matrix4x4d.identityMatrix().withVal(0, 0, 3).withVal(0, 1, 0.8);
        const inverse = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 1.0 / 3)
            .withVal(0, 1, -0.8 / 3);
        const placementStatus = body.setAffinePlacement(forward, inverse);
        // Transform the unit-sphere point (0.6, 0.8, 0). Convexity makes the
        // outward normal offset its exact distance to the transformed surface.
        const surface = forward.multiply(new Vector3Dd(0.6, 0.8, 0));
        const normal = new Vector3Dd(0.2, 0.64, 0);
        const unit = normal.multiply(1.0 / normal.length());

        // Action
        const firstContainment = body.classifyPointCertified(surface.add(unit.multiply(0.1001)), 0.1);
        const secondContainment = body.classifyPoint(surface.add(unit.multiply(0.1001)), 0.1);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
    });

    it("ShearedEllipsoidNormalOffsetsBracketTolerance", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const forward = Matrix4x4d.identityMatrix().withVal(0, 0, 3).withVal(0, 1, 0.8);
        const inverse = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 1.0 / 3)
            .withVal(0, 1, -0.8 / 3);
        const source = [
            new Vector3Dd(0.6, 0.8, 0),
            new Vector3Dd(-0.8, 0.6, 0),
            new Vector3Dd(0, 0.6, 0.8),
            new Vector3Dd(0.6, 0, 0.8),
            new Vector3Dd(-0.6, -0.8, 0),
        ];
        let definite = 0;

        // Action
        const placementStatus = body.setAffinePlacement(forward, inverse);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);

        for (let i = 0; i < 5; ++i) {
            // 1. Arrange
            const p = forward.multiply(source[i]);
            const n = new Vector3Dd(source[i].x() / 3, source[i].y() - (0.8 * source[i].x()) / 3, source[i].z());
            const u = n.multiply(1.0 / n.length());
            // Every outward normal ray of a convex ellipsoid has an exact
            // distance equal to its offset from the chosen surface point.
            const outside = body.classifyPoint(p.add(u.multiply(0.1001)), 0.1);
            if (outside === GeometryContainment.Outside) ++definite;

            // Action
            const near = body.classifyPoint(p.add(u.multiply(0.0999)), 0.1);

            // Assert
            if (near === GeometryContainment.Boundary) ++definite;
            expectTrue(outside === GeometryContainment.Outside || outside === GeometryContainment.Indeterminate);
            expectTrue(near === GeometryContainment.Boundary || near === GeometryContainment.Indeterminate);
        }

        // Assert
        expectGe(definite, 5);
    });

    it("RotatedReflectedEllipsoidUsesWorldTolerance", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ellipsoid = new SimpleBody();
        ellipsoid.setGeometryReference(sphere);
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const inverseRotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, 1)
            .withVal(1, 0, -1)
            .withVal(1, 1, 0);
        const forward = rotation.multiply(new Matrix4x4d().scale(-3, 2, 1));
        const inverse = new Matrix4x4d().scale(-1.0 / 3, 0.5, 1).multiply(inverseRotation);
        const placementStatus = ellipsoid.setAffinePlacement(forward, inverse);

        // Action
        const firstContainment = ellipsoid.classifyPoint(new Vector3Dd(), 0.1);
        const secondContainment = ellipsoid.classifyPoint(new Vector3Dd(0, 3.05, 0), 0.1);
        const thirdContainment = ellipsoid.classifyPoint(new Vector3Dd(0, 3.2, 0), 0.1);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
    });

    it("OpenSurfaceDoesNotAcquireFictitiousSolidInterior", () => {
        // 1. Arrange
        const plane = new InfinitePlane(1, 0, 0, 0);
        const ray = Ray.fromAffine(new Vector3Dd(-2, 0, 0), new Vector3Dd(1, 0, 0));
        const legacy = new RayHit(RayHit.DETAIL_NONE, false);
        const workspace = new GeometryQueryWorkspace();

        // Action
        const isHit = plane.doIntersectionFirstHit(ray, legacy);
        const hitStatus = plane.queryFirstHit(ray, new RayCrossingQuery(0, 4), workspace.hitResult());
        const solidStatus = plane.classifyRay(ray, new RayCrossingQuery(0, 4), workspace.solidResult());

        // Assert
        expectTrue(isHit);
        expectEq(RayFirstHitStatus.Hit, hitStatus);
        expectEq(RaySolidQueryStatus.Unsupported, solidStatus);
        expectTrue(workspace.solidResult().getInsideSegments().isEmpty());
    });

    it("SmallSphereNormalIsUnitAndZeroNormalUnavailable", () => {
        // 1. Arrange
        const sphere = new Sphere(1e-4);
        const ray = Ray.fromAffine(new Vector3Dd(0, 0, 3e-4), new Vector3Dd(0, 0, -1));
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);
        const unit = new Sphere(1);
        const center = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0));

        // Action
        const hitStatus = sphere.queryFirstHit(ray, new RayCrossingQuery(0, 1), hit);

        // Assert
        expectEq(RayFirstHitStatus.Hit, hitStatus);
        expectNear(1, hit.getNormal().z(), 1e-12);
        expectEq(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, hit.getAvailableDetailMask());

        // Action
        hit.reset(RayHit.DETAIL_NORMAL);
        unit.doExtraInformation(center, 0, hit);

        // Assert
        expectTrue(hit.isDetailAvailabilityKnown());
        expectEq(0, hit.getAvailableDetailMask() & RayHit.DETAIL_NORMAL);
    });
});
