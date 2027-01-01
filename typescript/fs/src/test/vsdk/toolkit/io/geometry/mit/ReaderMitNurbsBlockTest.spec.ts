// Port of cpp/base/src/test/vsdk/toolkit/io/geometry/mit/ReaderMitNurbsBlockTest.cpp
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { Exception } from "@vitral/base/java/lang/Exception";
import { NurbsCurve } from "@vitral/base/vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve";
import { NurbsSurface } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { ReaderMitScene } from "../../../../../../main/vsdk/toolkit/io/geometry/mit/ReaderMitScene.js";
import { TEMP_DIR } from "../../../ReaderTestPaths.js";

const CAMERA = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
const PLANE_CONTROLS = "control 0 0 0\ncontrol 0 2 0\ncontrol 2 0 0\ncontrol 2 2 0\n";

function readScene(text: string): SimpleScene {
    const path = `${TEMP_DIR}reader_mit_nurbs_${process.pid}.ray`;
    fs.writeFileSync(path, CAMERA + text);
    try {
        const scene = new SimpleScene();
        new ReaderMitScene().importEnvironment(path, scene);
        return scene;
    } finally {
        fs.rmSync(path);
    }
}

describe("ReaderMitNurbsBlockTest", () => {
    it("given_rationalCurve_when_reading_then_itIsAnArcOfCircle", () => {
        const scene = readScene(
            "nurbs curve 2\nknots 0 0 0\nknots 1 1 1 # the same list\n" +
                "control 1 0 0\ncontrol 1 1 0 0.70710678118654752\ncontrol 0 1 0\nend\n",
        );
        expect(scene.getSimpleBodies().size()).toBe(1);
        const curve = scene.getSimpleBodies().get(0).getGeometry();
        expect(curve).toBeInstanceOf(NurbsCurve);
        for (let u = 0; u <= 1; u += 0.125) {
            expect(Math.abs((curve as NurbsCurve).evaluatePoint(u).length() - 1)).toBeLessThanOrEqual(1e-14);
        }
    });

    it("given_surface_when_reading_then_controlPointsGoInTheOrderOfV", () => {
        const scene = readScene("nurbs surface 1 1\nuknots 0 0 1 1\nvknots 0 0 1 1\n" + PLANE_CONTROLS + "end\n");
        expect(scene.getSimpleBodies().size()).toBe(1);
        const surface = scene.getSimpleBodies().get(0).getGeometry();
        expect(surface).toBeInstanceOf(NurbsSurface);
        const point = (surface as NurbsSurface).evaluatePoint(0.25, 0.75);
        expect(point.distance(new Vector3Dd(0.5, 1.5, 0))).toBeLessThanOrEqual(1e-14);
    });

    it("given_malformedBlocks_when_reading_then_rejectsThem", () => {
        const uKnots = "uknots 0 0 1 1\n";
        const vKnots = "vknots 0 0 1 1\n";
        const surface = "nurbs surface 1 1\n";
        const curveControls = "control 0 0 0\ncontrol 1 0 0\n";
        const blocks = [
            "nurbs\nend\n",
            "nurbs solid 1\nend\n",
            "nurbs curve 0\nend\n",
            "nurbs curve 99\nend\n",
            "nurbs surface 1\nend\n",
            "nurbs curve 1\nknots 0 0 1 1\nend\n",
            "nurbs curve 1\nknots 0 1 0 1\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 1 x\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 0 0\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 0 1\n" + curveControls + "end\n",
            "nurbs curve 1\nuknots 0 0 1 1\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 1 1\ncontrol 0 0 0\ncontrol 1 0 0 0\nend\n",
            "nurbs curve 1\nknots 0 0 1 1\ncontrol 0 0 0\ncontrol 1 0 0 1 1\nend\n",
            "nurbs curve 1\nknots 0 0 1 1\nsphere 0 0 0 1\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 1 1\n" + curveControls,
            surface + uKnots + PLANE_CONTROLS + "end\n",
            surface + uKnots + vKnots + PLANE_CONTROLS + "control 0 0 0\nend\n",
            "csg union\n" + surface + uKnots + vKnots + PLANE_CONTROLS + "end\nend\n",
        ];
        blocks.forEach((block, index) => {
            expect(() => readScene(block), String(index)).toThrow(Exception);
        });
    });
});
