// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CertifiedContainmentTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectGt, expectNe, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgPointWitness } from "vsdk/toolkit/environment/scene/csg/CsgPointWitness.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { PlanarHalfSpace } from "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.js";
import { QuadricSurface } from "vsdk/toolkit/environment/geometry/volume/QuadricSurface.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

// The C++ sampler evaluates in long double; binary64 is used here.
class CertifiedContainmentSampler {
    // Signs of the local implicit description at ball samples: -1 inside, +1 outside.
    public static boxValue(p: number[]): number {
        let value = -1e300;
        for (let i = 0; i < 3; ++i) {
            const d = Math.abs(p[i]!) - 1.0;
            if (d > value) value = d;
        }
        return value;
    }
    public static halfSpaceValue(p: number[]): number {
        return p[0]! + 2.0 * p[1]! - p[2]! - 0.5;
    }
    public static ellipsoidValue(p: number[]): number {
        return 0.25 * p[0]! * p[0]! + p[1]! * p[1]! + p[2]! * p[2]! + 0.5 * p[0]! * p[1]! - 1.0;
    }
    public static value(family: number, p: number[]): number {
        return family === 0
            ? CertifiedContainmentSampler.boxValue(p)
            : family === 1
              ? CertifiedContainmentSampler.halfSpaceValue(p)
              : CertifiedContainmentSampler.ellipsoidValue(p);
    }
    public static local(inverse: Matrix4x4d, world: Vector3Dd, out: number[]): void {
        for (let i = 0; i < 3; ++i) {
            out[i] = inverse.get(i, 3);
            out[i] += inverse.get(i, 0) * world.x() + inverse.get(i, 1) * world.y() + inverse.get(i, 2) * world.z();
        }
    }
    // Returns -1/+1 when every sample has that sign, 0 when both appear.
    public static sampleSign(family: number, inverse: Matrix4x4d, centre: Vector3Dd, radius: number): number {
        let negative = false;
        let positive = false;
        const count = 96;
        for (let shell = 0; shell <= 2; ++shell) {
            const r = (radius * shell) / 2.0;
            for (let k = 0; k < count; ++k) {
                const z = 1.0 - (2.0 * k + 1.0) / count;
                const ring = Math.sqrt(1.0 - z * z);
                const angle = 2.399963229728653 * k;
                const q = centre.add(new Vector3Dd(ring * Math.cos(angle), ring * Math.sin(angle), z).multiply(r));
                const p: number[] = [0, 0, 0];
                CertifiedContainmentSampler.local(inverse, q, p);
                const v = CertifiedContainmentSampler.value(family, p);
                if (v < 0) negative = true;
                if (v > 0) positive = true;
                if (shell === 0) break;
            }
        }
        return negative && positive ? 0 : negative ? -1 : 1;
    }
}

describe("CertifiedContainmentTest", () => {
    /*
Certified containment for the basic solid families (stage F-1). Expected
results come from independent closed-form distances; placed cases are also
checked for soundness by sampling the world tolerance ball in long double.
*/
    it("BoxUsesEuclideanDistanceToItsBoundary", () => {
        // 1. Arrange
        const box = new Box(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

        // Action
        const firstContainment = box.classifyPointCertified(new Vector3Dd(0, 0, 0), 0.5);
        const secondContainment = box.classifyPointCertified(new Vector3Dd(0.95, 0, 0), 0.1);
        const thirdContainment = box.classifyPointCertified(new Vector3Dd(1.05, 0, 0), 0.1);
        const fourthContainment = box.classifyPointCertified(new Vector3Dd(1.2, 0, 0), 0.1);
        const fifthContainment = box.classifyPointCertified(new Vector3Dd(1.06, 1.06, 0), 0.1);
        const sixthContainment = box.classifyPointCertified(new Vector3Dd(1.08, 1.08, 0), 0.1);
        const seventhContainment = box.classifyPointCertified(new Vector3Dd(1, 0.5, 0), 0);
        const eighthContainment = box.classifyPointCertified(new Vector3Dd(0.5, 0.5, 0), 0);
        const ninthContainment = box.classifyPointCertified(new Vector3Dd(0, 0, 0), -1);
        const tenthContainment = box.classifyPoint(new Vector3Dd(1.08, 1.08, 0), 0.1);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        // Corner region: distance sqrt(2)*0.06 = 0.0849 and sqrt(2)*0.08 = 0.1131.
        expectEq(GeometryContainment.Boundary, fifthContainment);
        expectEq(GeometryContainment.Outside, sixthContainment);
        // A point exactly on a face is a boundary at zero tolerance.
        expectEq(GeometryContainment.Boundary, seventhContainment);
        expectEq(GeometryContainment.Inside, eighthContainment);
        expectEq(GeometryContainment.InvalidInput, ninthContainment);
        // The plain query delegates to the same certificate for positive tolerance.
        expectEq(GeometryContainment.Outside, tenthContainment);
    });

    it("HalfSpaceNormalizesItsCoefficients", () => {
        // 1. Arrange
        const half = new PlanarHalfSpace(2, 0, 0, -2); // x <= 1
        const oblique = new PlanarHalfSpace(1, 1, 0, 0); // distance (x+y)/sqrt(2)

        // Action
        const firstContainment = half.classifyPointCertified(new Vector3Dd(0.8, 5, 5), 0.1);
        const secondContainment = half.classifyPointCertified(new Vector3Dd(1.05, 0, 0), 0.1);
        const thirdContainment = half.classifyPointCertified(new Vector3Dd(0.95, 0, 0), 0.1);
        const fourthContainment = half.classifyPointCertified(new Vector3Dd(1.2, 0, 0), 0.1);
        const fifthContainment = oblique.classifyPointCertified(new Vector3Dd(0.1, 0, 0), 0.1);
        const sixthContainment = oblique.classifyPointCertified(new Vector3Dd(0.1, 0.1, 0), 0.1);
        const seventhContainment = new PlanarHalfSpace(0, 0, 0, 1).classifyPointCertified(new Vector3Dd(), 0.1);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Boundary, fifthContainment);
        expectEq(GeometryContainment.Outside, sixthContainment);
        expectEq(GeometryContainment.InvalidInput, seventhContainment);
    });

    it("QuadricProvesSidesAndSignChangesOnly", () => {
        // 1. Arrange
        // x^2/4 + y^2 + z^2 <= 1: semi-axes 2, 1, 1.
        const ellipsoid = new QuadricSurface(new Vector3Dd(0.25, 1, 1), new Vector3Dd(), new Vector3Dd(), -1);
        // A saddle with a mixed term: xy <= 1.
        const saddle = new QuadricSurface(new Vector3Dd(), new Vector3Dd(1, 0, 0), new Vector3Dd(), -1);
        // A tangent-only contact (x^2 <= 0) has no sign change and is not claimed.
        const slab = new QuadricSurface(new Vector3Dd(1, 0, 0), new Vector3Dd(), new Vector3Dd(), 0);

        // Action
        const firstContainment = ellipsoid.classifyPointCertified(new Vector3Dd(), 0.5);
        const secondContainment = ellipsoid.classifyPointCertified(new Vector3Dd(2.05, 0, 0), 0.1);
        const thirdContainment = ellipsoid.classifyPointCertified(new Vector3Dd(0, 0.95, 0), 0.1);
        const fourthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(2.3, 0, 0), 0.1);
        const fifthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(0, 1.5, 0), 0.1);
        const sixthContainment = ellipsoid.classifyPointCertified(new Vector3Dd(1.9, 0, 0), 0);
        const seventhContainment = ellipsoid.classifyPointCertified(new Vector3Dd(2, 0, 0), 0);
        const eighthContainment = saddle.classifyPointCertified(new Vector3Dd(1, 1, 0), 0.01);
        const ninthContainment = saddle.classifyPointCertified(new Vector3Dd(-1, 1, 0), 0.1);
        const tenthContainment = slab.classifyPointCertified(new Vector3Dd(0.01, 0, 0), 0.1);
        const eleventhContainment = slab.classifyPointCertified(new Vector3Dd(0.5, 0, 0), 0.1);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Outside, fifthContainment);
        // Zero tolerance: sides are proven by the sign of F; the surface itself is not.
        expectEq(GeometryContainment.Inside, sixthContainment);
        expectEq(GeometryContainment.Indeterminate, seventhContainment);
        expectEq(GeometryContainment.Boundary, eighthContainment);
        expectEq(GeometryContainment.Inside, ninthContainment);
        expectEq(GeometryContainment.Indeterminate, tenthContainment);
        expectEq(GeometryContainment.Outside, eleventhContainment);
    });

    it("PlacedFamiliesAreSoundUnderShearReflectionAndRotation", () => {
        // 1. Arrange
        const box = new Box(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        const half = new PlanarHalfSpace(1, 2, -1, -0.5);
        const ellipsoid = new QuadricSurface(new Vector3Dd(0.25, 1, 1), new Vector3Dd(0.5, 0, 0), new Vector3Dd(), -1);
        const geometries: Geometry[] = [box, half, ellipsoid];
        const placements = [
            new Matrix4x4d().translation(1, -2, 0.5).multiply(new Matrix4x4d().scale(3, 0.5, 1.5)),
            new Matrix4x4d().translation(-1, 0, 2).multiply(
                Matrix4x4d.identityMatrix()
                    .withVal(0, 1, 0.75)
                    .multiply(new Matrix4x4d().scale(-1, 2, 1)),
            ),
            new Matrix4x4d().axisRotation(0.7, 1, 2, 3).multiply(new Matrix4x4d().scale(2, 1, 0.25)),
        ];
        let definite = 0;
        let total = 0;

        // Action / Assert
        for (let family = 0; family < 3; ++family) {
            for (let placement = 0; placement < 3; ++placement) {
                const body = new SimpleBody();
                body.setGeometryReference(geometries[family]!);
                const inverse = placements[placement].inverse();
                expectEq(AffinePlacementStatus.Valid, body.setAffinePlacement(placements[placement], inverse));
                for (let step = -40; step <= 40; ++step) {
                    const local = new Vector3Dd(0.05 * step, 0.3, -0.2);
                    const world = placements[placement].multiply(local);
                    for (let t = 0; t < 2; ++t) {
                        const tolerance = t === 0 ? 0.05 : 0.2;
                        const result = body.classifyPointCertified(world, tolerance);
                        ++total;
                        if (result === GeometryContainment.Indeterminate) continue;
                        expectNe(GeometryContainment.Unsupported, result);
                        expectNe(GeometryContainment.InvalidInput, result);
                        ++definite;
                        const sign = CertifiedContainmentSampler.sampleSign(family, inverse, world, tolerance);
                        if (result === GeometryContainment.Inside) expectEq(-1, sign);
                        if (result === GeometryContainment.Outside) expectEq(1, sign);
                    }
                }
            }
        }

        // Assert
        // The certificates must decide most of the sweep, not merely stay sound.
        expectGt(definite, Math.trunc((total * 3) / 4));
    });

    it("AnisotropicBoxUsesTheTightAxisEnclosure", () => {
        // 1. Arrange
        const box = new Box(2, 2, 2); // [-1,1]^3
        const body = new SimpleBody();
        body.setGeometryReference(box);
        body.setPosition(new Vector3Dd(10, 0, 0));
        body.setScale(new Vector3Dd(-2, 3, 1)); // world x in [8,12], y in [-3,3]

        // Action
        const firstContainment = body.classifyPointCertified(new Vector3Dd(7.85, 0, 0), 0.1);
        const secondContainment = body.classifyPointCertified(new Vector3Dd(8.15, 0, 0), 0.1);
        const thirdContainment = body.classifyPointCertified(new Vector3Dd(8.05, 0, 0), 0.1);
        const fourthContainment = body.classifyPointCertified(new Vector3Dd(12.05, 0, 0), 0.06);
        const fifthContainment = body.classifyPointCertified(new Vector3Dd(12.07, 0, 0), 0.06);

        // Assert
        // World distance 0.15 from the x face. The enclosing local ball would have
        // radius about 0.117 against a local distance 0.075; the axis box is exact.
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        // The inner local ball has radius tolerance/3 = 0.02 against a local face
        // distance 0.025; two certified world samples still prove the boundary.
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(GeometryContainment.Outside, fifthContainment);
    });

    it("CsgLeavesOfEveryBasicFamilyAreCertified", () => {
        // 1. Arrange
        const block = new SimpleBody();
        const cut = new SimpleBody();
        const rounded = new SimpleBody();
        block.setGeometry(new Box(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1)));
        cut.setGeometry(new PlanarHalfSpace(0, 0, -1, 0)); // z >= 0
        rounded.setGeometry(new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -2.25));
        rounded.setScale(new Vector3Dd(1, 1, 0.5));
        const a = new CsgBodyOperand(block);
        const b = new CsgBodyOperand(cut);
        const c = new CsgBodyOperand(rounded);
        const root = new CsgTree(CsgOperation.DIFFERENCE);
        const isRootAAdded = root.addOperand(a);
        const isBAdded = root.addOperand(b);
        const witness = new CsgPointWitness();

        // Action
        const firstContainment = CsgPointClassification.classify(root, new Vector3Dd(0, 0, -0.5), 0.1);
        const secondContainment = CsgPointClassification.classify(root, new Vector3Dd(0, 0, 0.5), 0.1);
        const witnessContainment = CsgPointClassification.classifyWithWitness(
            root,
            new Vector3Dd(0, 0, 0.02),
            0.05,
            witness,
        );
        const both = new CsgTree(CsgOperation.INTERSECTION);
        const isBothAAdded = both.addOperand(a);
        const isCAdded = both.addOperand(c);
        const fourthContainment = CsgPointClassification.classify(both, new Vector3Dd(0, 0, 0.76), 0.05);
        const fifthContainment = CsgPointClassification.classify(both, new Vector3Dd(0, 0, 0.9), 0.05);
        const sixthContainment = CsgPointClassification.classify(both, new Vector3Dd(0, 0, 0.5), 0.05);

        // Assert
        expectTrue(isRootAAdded);
        expectTrue(isBAdded);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Boundary, witnessContainment);
        expectEq(1, witness.getLength());
        expectEq(b, witness.getOperand(0));
        expectTrue(witness.isReversed());
        expectTrue(isBothAAdded);
        expectTrue(isCAdded);
        // The scaled quadric reaches z = 0.75 on the axis; the box reaches z = 1.
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(GeometryContainment.Outside, fifthContainment);
        expectEq(GeometryContainment.Inside, sixthContainment);
    });
});
