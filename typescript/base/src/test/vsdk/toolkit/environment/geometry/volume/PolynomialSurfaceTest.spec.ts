// Port of java/base/src/test/vsdk/toolkit/environment/geometry/volume/PolynomialSurfaceTest.java
import { describe, it } from "vitest";
import { expectEq, expectNear, expectThrow } from "../../../GTestAssertions.js";
import { Double } from "java/lang/Double.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { ImplicitSolidTestFactory } from "./ImplicitSolidTestFactory.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { PolynomialSurface } from "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("PolynomialSurfaceTest", () => {
    it("TermIndicesFollowPovRayOrderAndRoundTrip", () => {
        // Action
        const firstTermIndex = PolynomialSurface.getTermIndex(4, 4, 0, 0);
        const secondTermIndex = PolynomialSurface.getTermIndex(4, 1, 3, 0);
        const thirdTermIndex = PolynomialSurface.getTermIndex(4, 0, 0, 0);
        const fourthTermIndex = PolynomialSurface.getTermIndex(2, 1, 1, 1);
        const fifthTermIndex = PolynomialSurface.getTermIndex(3, -1, 0, 0);

        // Assert
        expectEq(0, firstTermIndex);
        expectEq(10, secondTermIndex);
        expectEq(34, thirdTermIndex);
        expectEq(-1, fourthTermIndex);
        expectEq(-1, fifthTermIndex);

        // Action / Assert
        for (let order = PolynomialSurface.MINIMUM_ORDER; order <= PolynomialSurface.MAXIMUM_ORDER; ++order) {
            for (let i = 0; i < PolynomialSurface.getTermCount(order); ++i) {
                let x: number[] = [0],
                    y: number[] = [0],
                    z: number[] = [0],
                    w: number[] = [0];
                PolynomialSurface.getTermPowers(order, i, x, y, z, w);
                expectEq(order, x[0] + y[0] + z[0] + w[0]);
                expectEq(i, PolynomialSurface.getTermIndex(order, x[0], y[0], z[0]));
            }
        }

        expectThrow(IllegalArgumentException, () => new PolynomialSurface(1, false));

        expectThrow(IllegalArgumentException, () => new PolynomialSurface(8, false));
    });

    it("RayPolynomialsReproduceTheFieldAlongTheRay", () => {
        // 1. Arrange
        let quartic: PolynomialSurface = new PolynomialSurface(4, false);
        for (let i = 0; i < 35; ++i) quartic.getCoefficients()[i] = 0.25 * ((i * 7) % 11) - 1.0;
        const origin: Vector3Dd = new Vector3Dd(0.3, -0.7, 1.1),
            direction: Vector3Dd = new Vector3Dd(0.48, 0.6, 0.64);
        let special: number[] = new Array<number>(5).fill(0),
            general: number[] = new Array<number>(5).fill(0);
        quartic.getQuarticRayPolynomial(origin, direction, special);
        quartic.getRayPolynomial(origin, direction, general, 0.0);

        for (let t = -2; t <= 2; t += 0.5) {
            const expected: number = quartic.evaluate(origin.add(direction.multiply(t)));

            // Action
            const specialValue = ImplicitSolidTestFactory.evaluateUnivariate(special, 4, t);
            const generalValue = ImplicitSolidTestFactory.evaluateUnivariate(general, 4, t);

            // Assert
            expectNear(specialValue, expected, 1e-9 * (1 + JavaMath.abs(expected)));
            expectNear(generalValue, expected, 1e-9 * (1 + JavaMath.abs(expected)));
        }
    });

    it("TorusCrossingsClassificationAndDetail", () => {
        for (let sturm = 0; sturm < 2; ++sturm) {
            // 1. Arrange
            const solid: PolynomialSurface = ImplicitSolidTestFactory.createTorus(sturm !== 0);
            const ray: Ray = Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(2, 0, 0));
            const query: RayCrossingQuery = new RayCrossingQuery(0, Double.POSITIVE_INFINITY);
            let crossings: RayCrossingTestCollector = new RayCrossingTestCollector();
            const expected: number[] = [1.25, 1.75, 3.25, 3.75];
            let classification: RaySolidClassification = new RaySolidClassification();

            let hit: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            let boundary: RayBoundary = new RayBoundary();

            // Action
            const support = solid.emitRayCrossings(ray, query, crossings);
            const solidStatus = solid.classifyRay(ray, query, classification);
            const boundaryHitStatus = solid.queryFirstHit(ray, query, hit, boundary);
            const secondHitStatus = solid.queryFirstHit(
                new Ray(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -1)),
                query,
                null,
            );

            // Assert
            expectEq(RayCrossingSupport.Supported, support);
            expectEq(4, crossings.roots.size());
            for (let i = 0; i < 4; ++i) {
                expectNear(crossings.roots.get(i), expected[i], 1e-9);
                expectEq(i % 2 === 0 ? RayCrossingKind.Entering : RayCrossingKind.Leaving, crossings.kinds.get(i));
            }
            expectEq(RaySolidQueryStatus.Supported, solidStatus);
            expectEq(4, classification.getBoundaries().size());
            expectEq(5, classification.getInsideSegments().size());
            for (let i = 0; i < 5; ++i) expectEq(i % 2 === 1, classification.getInsideSegments().get(i));
            expectEq(RayFirstHitStatus.Hit, boundaryHitStatus);
            expectNear(boundary.getT(), 1.25, 1e-9);
            expectNear(hit.getPoint().x(), -2.5, 1e-9);
            expectNear(hit.getNormal().x(), -1, 1e-9);
            expectEq(RayFirstHitStatus.Miss, secondHitStatus);
        }
    });

    it("CertifiedContainmentAndUnboundedBounds", () => {
        // 1. Arrange
        const solid: PolynomialSurface = ImplicitSolidTestFactory.createTorus(false);

        // Action
        const firstContainment = solid.classifyPointCertified(new Vector3Dd(2, 0, 0), 0.1);
        const secondContainment = solid.classifyPointCertified(new Vector3Dd(0, 0, 0), 0.1);
        const thirdContainment = solid.classifyPointCertified(new Vector3Dd(2.5, 0, 0), 0.01);
        const fourthContainment = solid.classifyPoint(new Vector3Dd(0, 2, 0.2), 0);
        const fifthContainment = solid.classifyBoxCertified(new Vector3Dd(0, 0, 3), new Vector3Dd(0.5, 0.5, 0.5));
        let bounds: GeometryBounds = new GeometryBounds();
        solid.getBounds(bounds);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Inside, fourthContainment);
        expectEq(GeometryContainment.Outside, fifthContainment);
        expectEq(GeometryBounds.Kind.Unbounded, bounds.getKind());
    });

    it("SexticUsesTheGeneralExpansion", () => {
        // 1. Arrange
        // |p|^6 - 1: the unit sphere written as an order 6 polynomial.
        let solid: PolynomialSurface = new PolynomialSurface(6, false);
        let a: number[] = solid.getCoefficients();
        let classification: RaySolidClassification = new RaySolidClassification();

        // Action
        a[PolynomialSurface.getTermIndex(6, 6, 0, 0)] = 1;
        a[PolynomialSurface.getTermIndex(6, 0, 6, 0)] = 1;
        a[PolynomialSurface.getTermIndex(6, 0, 0, 6)] = 1;
        a[PolynomialSurface.getTermIndex(6, 4, 2, 0)] = 3;
        a[PolynomialSurface.getTermIndex(6, 4, 0, 2)] = 3;
        a[PolynomialSurface.getTermIndex(6, 2, 4, 0)] = 3;
        a[PolynomialSurface.getTermIndex(6, 0, 4, 2)] = 3;
        a[PolynomialSurface.getTermIndex(6, 2, 0, 4)] = 3;
        a[PolynomialSurface.getTermIndex(6, 0, 2, 4)] = 3;
        a[PolynomialSurface.getTermIndex(6, 2, 2, 2)] = 6;
        a[PolynomialSurface.getTermIndex(6, 0, 0, 0)] = -1;
        const firstSolidStatus = solid.classifyRay(
            new Ray(new Vector3Dd(-3, 0.6, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            classification,
        );

        // Assert
        expectEq(RaySolidQueryStatus.Supported, firstSolidStatus);
        expectEq(2, classification.getBoundaries().size());
        expectNear(classification.getBoundaries().get(0).getT(), 2.2, 1e-8);
        expectNear(classification.getBoundaries().get(1).getT(), 3.8, 1e-8);

        // Action
        const secondSolidStatus = solid.classifyRay(
            new Ray(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(Double.NEGATIVE_INFINITY, 10),
            classification,
        );

        // Assert
        expectEq(RaySolidQueryStatus.Unsupported, secondSolidStatus);
    });
});
