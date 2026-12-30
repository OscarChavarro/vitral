// Port of cpp/base/src/test/vsdk/toolkit/mathCore/numerics/FloatingIntervalTest.cpp
import { describe, it } from "vitest";
import {
    expectEq,
    expectFalse,
    expectGe,
    expectGt,
    expectLe,
    expectLt,
    expectThrow,
    expectTrue,
} from "../../GTestAssertions.js";
import { Double } from "java/lang/Double.js";
import { FloatingInterval } from "vsdk/toolkit/mathCore/numerics/FloatingInterval.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("FloatingIntervalTest", () => {
    it("OutwardRoundingAndFailureCases", () => {
        // 1. Arrange
        const minValue = Double.MIN_VALUE;

        // Action
        const sum = FloatingInterval.exact(0.1).add(FloatingInterval.exact(0.2));
        const quotient = FloatingInterval.exact(1).divide(FloatingInterval.exact(3));
        const actualQuotient = FloatingInterval.exact(1).divide(FloatingInterval.exact(0));
        const product = FloatingInterval.exact(Double.MAX_VALUE).multiply(FloatingInterval.exact(2));
        const tiny = FloatingInterval.exact(Double.MIN_VALUE).multiply(FloatingInterval.exact(0.5));

        // Assert
        expectTrue(FloatingInterval.isSupportedEnvironment());
        expectTrue(sum.isValid());
        expectLe(sum.getLower(), 0.3);
        expectGe(sum.getUpper(), 0.3);
        expectTrue(quotient.isValid());
        expectLt(quotient.getLower(), 1.0 / 3.0);
        expectGt(quotient.getUpper(), 1.0 / 3.0);
        expectFalse(actualQuotient.isValid());
        expectFalse(product.isValid());
        expectTrue(tiny.isValid());
        expectLe(tiny.getLower(), 0);
        expectGe(tiny.getUpper(), minValue);
        // Not ported: the cpp test switches the rounding mode with fesetround and
        // expects the certified queries to refuse it; JavaScript arithmetic is always
        // round-to-nearest, so a directed rounding mode cannot be set.
    });

    it("BoundsContainIndependentExactRationalResults", () => {
        // 1. Arrange
        // Selected floor and ceiling endpoints from
        // generate_interval_reference.py, using exact rational arithmetic.
        const cases = [
            [0.1, 0.2, 0, 0.3, 0.30000000000000004],
            [0.1, 0.2, 2, 0.02, 0.020000000000000004],
            [-0.1, 0.2, 1, -0.30000000000000004, -0.3],
            [1e-300, 1e-20, 0, 1e-20, 1.0000000000000001e-20],
            [1e-300, 1e-20, 2, 1e-320, 1.0005e-320],
            [1e-300, 1e-20, 3, 1.0000000000000001e-280, 1.0000000000000002e-280],
            [1e150, 1e140, 1, 9.999999998999999e149, 9.999999999e149],
            [1e150, 1e140, 2, 9.999999999999999e289, 1e290],
            [1.0000000000000002, 0.9999999999999999, 1, 3.3306690738754696e-16, 3.3306690738754696e-16],
            [1.0000000000000002, 0.9999999999999999, 3, 1.0000000000000002, 1.0000000000000004],
            [-1e-200, -1e-110, 2, 1e-310, 1.00000000000005e-310],
            [1, 3, 3, 0.3333333333333333, 0.33333333333333337],
            [1e-200, 1e100, 3, 9.999999999999999e-301, 1e-300],
        ];

        // Assert
        expectTrue(FloatingInterval.isSupportedEnvironment());

        for (let i = 0; i < 13; ++i) {
            // 1. Arrange
            const a = FloatingInterval.exact(cases[i][0]);
            const b = FloatingInterval.exact(cases[i][1]);
            let result = new FloatingInterval();

            // Action
            switch (cases[i][2]) {
                case 0:
                    result = a.add(b);
                    break;
                case 1:
                    result = a.subtract(b);
                    break;
                case 2:
                    result = a.multiply(b);
                    break;
                default:
                    result = a.divide(b);
                    break;
            }

            // Assert
            expectTrue(result.isValid());
            expectLe(result.getLower(), cases[i][3]);
            expectGe(result.getUpper(), cases[i][4]);
        }
    });

    it("IntrinsicSphereTolerancePreservesUncertainty", () => {
        // 1. Arrange
        const sphere = new Sphere(3);

        // Action
        const firstContainment = sphere.classifyPoint(new Vector3Dd(2.8, 0, 0), 0.1);
        const secondContainment = sphere.classifyPoint(new Vector3Dd(3.05, 0, 0), 0.1);
        const thirdContainment = sphere.classifyPoint(new Vector3Dd(3.2, 0, 0), 0.1);
        const fourthContainment = sphere.classifyPoint(new Vector3Dd(3.1, 0, 0), 0.1);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
        expectEq(GeometryContainment.Indeterminate, fourthContainment);

        // Action / Assert
        expectThrow(IllegalStateException, () => sphere.doContainmentTest(new Vector3Dd(3.1, 0, 0), 0.1));

        // Action
        const fifthContainment = sphere.classifyPoint(new Vector3Dd(3, 0, 0), 0);

        // Assert
        expectEq(GeometryContainment.Boundary, fifthContainment);
    });

    it("DeterministicStressContainsExactRationalBounds", () => {
        // 1. Arrange
        // Generated by generate_interval_stress_reference.py using exact rationals.
        const cases = [
            [7.146546754040844e-69, 7.146546754040845e-69, 0, 1.4293093508081688e-68, 1.429309350808169e-68],
            [-3.5566057525170395e21, -1.4583237856775876e33, 1, 1.4583237856740308e33, 1.458323785674031e33],
            [-8.11391527557009e84, -1.5651942759869695e-82, 2, 1269.985374516554, 1269.9853745165542],
            [-7.005861629145818e116, 2.093032075091621e26, 3, -3.347230896516071e90, -3.3472308965160706e90],
            [1.7111650208095105e-80, 3951736602112120.0, 0, 3951736602112120.0, 3951736602112120.5],
            [-3.899596746493458e-148, -1.4313098573698764e53, 1, 1.4313098573698762e53, 1.4313098573698764e53],
            [-2.9147068561821865e67, 3.2035585822490825e-138, 2, -9.337434163862687e-71, -9.337434163862685e-71],
            [-1.0036314697615076e56, 8.595075937226869e-51, 3, -1.1676819112377978e106, -1.1676819112377976e106],
            [-1.690969726056025e-14, -5.55933477059183e44, 0, -5.559334770591831e44, -5.55933477059183e44],
            [-4.3388294890186107e42, -1.7015852866887574e116, 1, 1.701585286688757e116, 1.7015852866887574e116],
            [-1.894326392189219e53, 2.329431193695396e-17, 2, -4.412702989006026e36, -4.412702989006025e36],
            [-1.0208457775245834e153, -1.0208457775245832e153, 3, 1.0, 1.0000000000000002],
            [-4.562818881199697e85, 2.7172586259056785e-72, 0, -4.562818881199697e85, -4.562818881199696e85],
            [2.960898220504463e-40, 6.649198969387046e-112, 1, 2.9608982205044627e-40, 2.960898220504463e-40],
            [-6646668405780803.0, 2.848094402563231e110, 2, -1.893033908219818e126, -1.8930339082198176e126],
            [8.454772843731548e-50, 1.1089667819206423e73, 3, 7.624009106105553e-123, 7.624009106105555e-123],
            [2.8086253420183986e58, -1.0792115406317105e-124, 0, 2.808625342018398e58, 2.8086253420183986e58],
            [1.5882786408807579e-99, 2.964314447997346e-102, 1, 1.5853143264327605e-99, 1.5853143264327607e-99],
            [-2.680570190843948e104, 6.248135193642002e67, 2, -1.6748564948439732e172, -1.674856494843973e172],
            [-4.931861314370597e-21, -3.391881745352832e-46, 3, 1.4540192390632924e25, 1.4540192390632926e25],
            [1.3741384403734075e70, -2.044099822357928e149, 0, -2.044099822357928e149, -2.0440998223579277e149],
            [7.652799199332246e21, 3.9278002242702226e-89, 1, 7.652799199332245e21, 7.652799199332246e21],
            [3.75199107563365e-22, 3.7519910756336506e-22, 2, 1.4077437031634557e-43, 1.4077437031634559e-43],
            [-9.094398980472972e-147, 1.3287552253160717e-133, 3, -6.844299692826934e-14, -6.844299692826933e-14],
            [1.0265886784318475e108, -1.916315795976818e61, 0, 1.0265886784318473e108, 1.0265886784318475e108],
            [1.1188068606861152e53, 1.2393022779389087e70, 1, -1.2393022779389087e70, -1.2393022779389085e70],
            [4.027621290101606e-63, 7.831154528608348e-129, 2, 3.154092470549859e-191, 3.1540924705498595e-191],
            [1.4998938791684562e66, -1.0134956380621436e-78, 3, -1.4799213956523103e144, -1.4799213956523101e144],
            [-3.291038874024351e20, -4.5813304442681997e-125, 0, -3.2910388740243515e20, -3.291038874024351e20],
            [6.628538733888976e-24, -154744931.69699302, 1, 154744931.69699302, 154744931.69699305],
            [-9.205481630175304e-152, -1.3587824594568078e55, 2, 1.2508246969934063e-96, 1.2508246969934066e-96],
            [-7.960151267585567e-87, -7.998774084540255e-37, 3, 9.951714079499587e-51, 9.951714079499588e-51],
            [-4.630168634212488e158, -4.834134258630453e-18, 0, -4.630168634212489e158, -4.630168634212488e158],
            [3.847223730397442e-117, 3.847223730397443e-117, 1, -7.044203657368268e-133, -7.044203657368268e-133],
            [-6.833021388605202e-77, -2.7067301603686296e107, 2, 1.8495145078981634e31, 1.8495145078981637e31],
            [-2.715791966617085e-97, -1.816861271330557e-46, 3, 1.4947712351357492e-51, 1.4947712351357495e-51],
            [7.971032764418196e55, -7.402207684804431e-112, 0, 7.971032764418195e55, 7.971032764418196e55],
            [-4.882773892133515e24, 4.0718275219942044e-82, 1, -4.882773892133516e24, -4.882773892133515e24],
            [-2.4793688191233346e-64, 2.3867158809198215e-110, 2, -5.917548935259088e-174, -5.917548935259087e-174],
            [4.947951554127676e144, 3.666361594251627e40, 3, 1.3495536179206691e104, 1.3495536179206693e104],
            [-2.3530147634202964e-72, -5.951630108185943e-73, 0, -2.948177774238891e-72, -2.9481777742388903e-72],
            [1.5835292443330722e-25, 5.230194477104014e-79, 1, 1.583529244333072e-25, 1.5835292443330722e-25],
            [-8.439740587736398e-115, 9.917447007016836e-9, 2, -8.370068003184486e-123, -8.370068003184485e-123],
            [2.1679518598992123e-100, 8.955389978715759e-95, 3, 2.4208346761579058e-6, 2.420834676157906e-6],
            [-3.248475655729729e-55, -3.2484756557297285e-55, 0, -6.496951311459458e-55, -6.496951311459457e-55],
            [-2.5154338451103455e-142, 1.2809559014651951e-48, 1, -1.2809559014651952e-48, -1.2809559014651951e-48],
            [-370705540480549.56, -1.6058651255974986e60, 2, 5.953030993234863e74, 5.953030993234864e74],
            [-8.912909900324393e-70, -2.392715657549679e78, 3, 3.725018420889962e-148, 3.725018420889963e-148],
            [7.521179311428108e19, 4.300536432303738e-10, 0, 7.521179311428108e19, 7.52117931142811e19],
            [-4.6044121992001574e-126, -1.321209905758332e67, 1, 1.3212099057583318e67, 1.321209905758332e67],
            [-5.8223902096831565e134, 1.466369558975731e-114, 2, -8.537775763957706e20, -8.537775763957704e20],
            [5.0903072198465135e120, -1.4937149639888107e84, 3, -3.407816981529982e36, -3.407816981529981e36],
            [8.526842899455951e-27, -1.999149353405858e-7, 0, -1.999149353405858e-7, -1.9991493534058578e-7],
            [-4.092137893802181e140, 1.5403752585329928e89, 1, -4.092137893802182e140, -4.092137893802181e140],
            [-1.156487437800255e-147, -1.5947101103409532e-31, 2, 1.8442622095423708e-178, 1.844262209542371e-178],
            [1.696053312351897e104, 1.6960533123518972e104, 3, 0.9999999999999998, 0.9999999999999999],
            [-2.5248682808900746e-8, -4.261666906767745e16, 0, -4.261666906767746e16, -4.261666906767745e16],
            [5.2751611350313e116, 0.001492527481737261, 1, 5.2751611350312994e116, 5.2751611350313e116],
            [-1.2280760209282201e66, -5.6334765238469545e20, 2, 6.918337433398509e86, 6.91833743339851e86],
            [6.357995500901358e-124, -1.317484762865612e-131, 3, -48258588.48699183, -48258588.48699182],
            [4.487976006258921e-134, -8.20423364170612e158, 0, -8.20423364170612e158, -8.204233641706119e158],
            [1.4366870856264788e68, 8.423740531088334e155, 1, -8.423740531088334e155, -8.423740531088333e155],
            [-7.288522672983534e32, -8.27933867935607e71, 2, 6.034414768179625e104, 6.034414768179627e104],
            [-3.2203343329787468e150, -4.3538290944758115e85, 3, 7.396556601325357e64, 7.396556601325358e64],
        ];

        // Assert
        expectTrue(FloatingInterval.isSupportedEnvironment());

        for (let i = 0; i < 64; ++i) {
            // 1. Arrange
            const a = FloatingInterval.exact(cases[i][0]);
            const b = FloatingInterval.exact(cases[i][1]);
            let result = new FloatingInterval();

            // Action
            switch (cases[i][2]) {
                case 0:
                    result = a.add(b);
                    break;
                case 1:
                    result = a.subtract(b);
                    break;
                case 2:
                    result = a.multiply(b);
                    break;
                default:
                    result = a.divide(b);
                    break;
            }

            // Assert
            expectTrue(result.isValid());
            expectLe(result.getLower(), cases[i][3]);
            expectGe(result.getUpper(), cases[i][4]);
        }
    });
});
