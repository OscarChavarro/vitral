// Port of java/base/src/test/vsdk/toolkit/environment/geometry/volume/HeightFieldSolidTest.java
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectGt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { Double } from "java/lang/Double.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { HeightFieldSolid } from "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.js";
import { HeightFieldTestFactory } from "./HeightFieldTestFactory.js";
import { HeightFieldTraceResult } from "vsdk/toolkit/environment/geometry/volume/HeightFieldTraceResult.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("HeightFieldSolidTest", () => {
    it("PlaneFieldHasExactCrossingsNormalAndContainment", () => {
        // 1. Arrange
        const solid: HeightFieldSolid = HeightFieldTestFactory.createPlane();
        let classification: RaySolidClassification = new RaySolidClassification();

        let hit: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        const length: number = JavaMath.sqrt(0.25 + 1 + 0.0625);

        // The PovRay traversal agrees on a slanted ray.
        const slanted: Ray = Ray.fromAffine(new Vector3Dd(1.3, 10, 2.6), new Vector3Dd(0.1, -1, -0.05));
        let depth: number[] = [0];

        // Action
        const ray: Ray = Ray.fromAffine(new Vector3Dd(1.3, 10, 2.6), new Vector3Dd(0, -1, 0));

        // Assert
        expectTrue(solid.isValid());

        // Action
        const raySolidStatus = solid.classifyRay(
            ray,
            new RayCrossingQuery(0, Double.POSITIVE_INFINITY),
            classification,
        );
        const hitStatus = solid.queryFirstHit(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), hit);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, raySolidStatus);
        expectEq(2, classification.getBoundaries().size());
        expectNear(classification.getBoundaries().get(0).getT(), 10 - 2.3, 1e-12);
        expectEq(0, classification.getBoundaries().get(0).getSurfaceIndex());
        expectNear(classification.getBoundaries().get(1).getT(), 10, 1e-12);
        expectEq(3, classification.getBoundaries().get(1).getSurfaceIndex());
        expectEq(3, classification.getInsideSegments().size());
        expectFalse(classification.getInsideSegments().get(0));
        expectTrue(classification.getInsideSegments().get(1));
        expectFalse(classification.getInsideSegments().get(2));
        expectEq(RayFirstHitStatus.Hit, hitStatus);
        expectNear(hit.getNormal().x(), -0.5 / length, 1e-12);
        expectNear(hit.getNormal().y(), 1 / length, 1e-12);
        expectNear(hit.getNormal().z(), -0.25 / length, 1e-12);

        // Action
        const slantedSolidStatus = solid.classifyRay(
            slanted,
            new RayCrossingQuery(0, Double.POSITIVE_INFINITY),
            classification,
        );
        const firstTraceResult = solid.traceFirstHit(new Vector3Dd(1.3, 10, 2.6), new Vector3Dd(0.1, -1, -0.05), depth);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, slantedSolidStatus);
        expectFalse(classification.getBoundaries().isEmpty());
        expectEq(HeightFieldTraceResult.Hit, firstTraceResult);
        expectNear(depth[0], classification.getBoundaries().get(0).getT(), 1e-9);

        // Action
        const secondTraceResult = solid.traceFirstHit(new Vector3Dd(1.3, 10, 2.6), new Vector3Dd(0, 1, 0), depth);
        const firstContainment = solid.classifyPoint(new Vector3Dd(1.3, 1, 2.6), 0);
        const secondContainment = solid.classifyPoint(new Vector3Dd(1.3, 3, 2.6), 0);
        const thirdContainment = solid.classifyPointCertified(new Vector3Dd(1.3, 1, 2.6), 1e-6);
        const fourthContainment = solid.classifyPointCertified(new Vector3Dd(1.3, 3.9, 2.6), 1e-6);
        const fifthContainment = solid.classifyPointCertified(new Vector3Dd(1.3, 2.3, 2.6), 1e-6);
        const sixthContainment = solid.classifyPoint(new Vector3Dd(3.5, 1, 2), 0);

        let bounds: GeometryBounds = new GeometryBounds();
        solid.getBounds(bounds);

        // Assert
        expectEq(HeightFieldTraceResult.MissedBounds, secondTraceResult);

        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Inside, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Boundary, fifthContainment);
        expectEq(GeometryContainment.Outside, sixthContainment);
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectDoubleEq(bounds.getMaximum().y(), 1 + 1.5 + 0.75);
    });

    it("TraversalAndExactClassificationAgreeOnHills", () => {
        // 1. Arrange
        const solid: HeightFieldSolid = HeightFieldTestFactory.createHills();
        let compared: number = 0;

        // Action / Assert
        for (let i = 0; i < 400; ++i) {
            const origin: Vector3Dd = new Vector3Dd(-3 + 0.055 * i, 9, 1.013 + 0.037 * i);
            const direction: Vector3Dd = new Vector3Dd(
                JavaMath.cos(0.3 * i),
                -1.1 - 0.4 * JavaMath.sin(0.7 * i),
                JavaMath.sin(0.3 * i),
            );
            const ray: Ray = Ray.fromAffine(origin, direction);
            let classification: RaySolidClassification = new RaySolidClassification();
            expectEq(
                RaySolidQueryStatus.Supported,
                solid.classifyRay(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), classification),
                "" + i,
            );
            // Membership between boundaries matches point containment.
            for (let k = 0; k + 1 < classification.getBoundaries().size(); ++k) {
                const t: number =
                    0.5 *
                    (classification.getBoundaries().get(k).getT() +
                        classification
                            .getBoundaries()
                            .get(k + 1)
                            .getT());
                const c: GeometryContainment = solid.classifyPoint(origin.add(direction.multiply(t)), 0);
                expectEq(classification.getInsideSegments().get(k + 1), c === GeometryContainment.Inside, "" + i);
            }
            let depth: number[] = [0];
            if (solid.traceFirstHit(origin, direction, depth) !== HeightFieldTraceResult.Hit) continue;
            // The PovRay traversal may report hits on cells just outside the box.
            const p: Vector3Dd = origin.add(direction.multiply(depth[0]));
            if (p.x() < 1 || p.x() > 15 || p.z() < 1 || p.z() > 15) continue;
            expectFalse(classification.getBoundaries().isEmpty(), "" + i);
            const first: RayBoundary = classification.getBoundaries().get(0);
            if (first.getSurfaceIndex() !== 0) continue;
            expectNear(depth[0], first.getT(), 1e-6 * (1 + first.getT()), "" + i);
            ++compared;
        }

        // Assert
        expectGt(compared, 150);
    });

    it("CertifiedBoxesAndInvalidGrids", () => {
        // 1. Arrange
        const solid: HeightFieldSolid = HeightFieldTestFactory.createPlane();
        let outside: HeightFieldSolid = new HeightFieldSolid(3, 3, new Vector3Dd(0, 0, 0), new Vector3Dd(4, 1, 2));
        let classification: RaySolidClassification = new RaySolidClassification();

        // Action
        const firstContainment = solid.classifyBoxCertified(new Vector3Dd(2, 0.5, 2), new Vector3Dd(0.4, 0.2, 0.4));
        const secondContainment = solid.classifyBoxCertified(new Vector3Dd(2, 4.6, 2), new Vector3Dd(0.4, 0.2, 0.4));
        const thirdContainment = solid.classifyBoxCertified(new Vector3Dd(2, 2.5, 2), new Vector3Dd(0.4, 0.5, 0.4));

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Indeterminate, thirdContainment);
        expectFalse(outside.isValid());

        // Action
        const solidStatus = outside.classifyRay(
            Ray.fromAffine(new Vector3Dd(1, 5, 1), new Vector3Dd(0, -1, 0)),
            new RayCrossingQuery(0, Double.POSITIVE_INFINITY),
            classification,
        );

        // Assert
        expectEq(RaySolidQueryStatus.Indeterminate, solidStatus);
    });
});
