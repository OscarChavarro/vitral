// Port of java/base/src/test/vsdk/toolkit/environment/geometry/volume/BlobSolidTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectGe, expectLe, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { BlobComponent } from "vsdk/toolkit/environment/geometry/volume/BlobComponent.js";
import { BlobSolid } from "vsdk/toolkit/environment/geometry/volume/BlobSolid.js";
import { Double } from "java/lang/Double.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("BlobSolidTest", () => {
    it("SingleComponentIsTheThresholdSphere", () => {
        // 1. Arrange
        // (1 - d^2/4)^2 > 0.5 inside d^2 < 4 (1 - sqrt(0.5)).
        const radius: number = JavaMath.sqrt(4.0 * (1.0 - JavaMath.sqrt(0.5)));

        for (let sturm = 0; sturm < 2; ++sturm) {
            let blob: BlobSolid = new BlobSolid(0.5, sturm !== 0);
            blob.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 2.0, 1.0));
            const ray: Ray = Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0));
            let classification: RaySolidClassification = new RaySolidClassification();
            let hit: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

            // Action
            const solidStatus = blob.classifyRay(ray, new RayCrossingQuery(0, 20), classification);
            const isHit = blob.doIntersectionFirstHit(ray, hit);
            const firstContainment = blob.classifyPointCertified(new Vector3Dd(0, 0, 0), 0.1);
            const secondContainment = blob.classifyPointCertified(new Vector3Dd(3, 0, 0), 0.5);
            const thirdContainment = blob.classifyPointCertified(new Vector3Dd(0, radius, 0), 0.01);

            // Assert
            expectEq(RaySolidQueryStatus.Supported, solidStatus);
            expectEq(2, classification.getBoundaries().size());
            expectNear(classification.getBoundaries().get(0).getT(), 5 - radius, 1e-9);
            expectNear(classification.getBoundaries().get(1).getT(), 5 + radius, 1e-9);
            expectFalse(classification.getInsideSegments().get(0));
            expectTrue(classification.getInsideSegments().get(1));
            expectTrue(isHit);
            expectNear(hit.getNormal().x(), -1, 1e-12);
            expectEq(GeometryContainment.Inside, firstContainment);
            expectEq(GeometryContainment.Outside, secondContainment);
            expectEq(GeometryContainment.Boundary, thirdContainment);
        }
    });

    it("OverlappingComponentsMergeAndBoundsFollowStrengthSigns", () => {
        // 1. Arrange
        let blob: BlobSolid = new BlobSolid(0.6, false);
        blob.addComponent(new BlobComponent(new Vector3Dd(-0.8, 0, 0), 1.5, 1.0));
        blob.addComponent(new BlobComponent(new Vector3Dd(0.8, 0, 0), 1.5, 1.0));
        let crossings: RayCrossingTestCollector = new RayCrossingTestCollector();

        // Action
        const support = blob.emitRayCrossings(
            Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, Double.POSITIVE_INFINITY),
            crossings,
        );
        const containment = blob.classifyPoint(new Vector3Dd(0, 0, 0), 0);
        let bounds: GeometryBounds = new GeometryBounds();
        blob.getBounds(bounds);
        blob.addComponent(new BlobComponent(new Vector3Dd(10, 0, 0), 1.0, -1.0));

        // Assert
        expectEq(RayCrossingSupport.Supported, support);
        expectEq(2, crossings.roots.size());
        expectEq(RayCrossingKind.Entering, crossings.kinds.get(0));
        expectEq(RayCrossingKind.Leaving, crossings.kinds.get(1));
        expectEq(GeometryContainment.Inside, containment);
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectLe(bounds.getMinimum().x(), -2.3);
        expectGe(bounds.getMaximum().x(), 2.3);
        expectLe(bounds.getMaximum().x(), 2.3 + 1e-12);

        // Action
        blob.getBounds(bounds);
        let everywhere: BlobSolid = new BlobSolid(-0.1, false);
        everywhere.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 1.0, 1.0));

        // Assert
        expectLe(bounds.getMaximum().x(), 2.3 + 1e-12);

        // Action
        everywhere.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unbounded, bounds.getKind());
        expectTrue(new BlobComponent(new Vector3Dd(0, 0, 0), 1e-6, 1.0).isDegenerate());
    });
});
