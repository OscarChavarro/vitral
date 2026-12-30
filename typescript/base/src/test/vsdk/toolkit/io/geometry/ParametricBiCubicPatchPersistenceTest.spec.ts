// Port of
// java/base/src/test/vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistenceTest.java.
// The documents are the minimal DOM of XmlTestDocuments (Node has no DOM).
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { ParametricCurve } from "vsdk/toolkit/environment/geometry/curve/ParametricCurve.js";
import { ParametricBiCubicPatch } from "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.js";
import { XmlException } from "vsdk/toolkit/io/XmlException.js";
import { ParametricBiCubicPatchPersistence } from "vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistence.js";
import { newDocument, parse, throughIndentedText } from "./XmlTestDocuments.js";

/** The contour of the Ferguson patch created by the scene editor */
function editorContour(): ParametricCurve {
    const contour = new ParametricCurve();
    contour.addPoint(
        [new Vector3Dd(0, 0, 0), new Vector3Dd(0, -1, 0), new Vector3Dd(1, 0, 0)],
        ParametricCurve.HERMITE,
    );
    contour.addPoint([new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)], ParametricCurve.HERMITE);
    contour.addPoint(
        [new Vector3Dd(1, 1, 0.4), new Vector3Dd(0, 1, 0), new Vector3Dd(-1, 0, 0)],
        ParametricCurve.HERMITE,
    );
    contour.addPoint(
        [new Vector3Dd(0, 1, 0), new Vector3Dd(-1, 0, 0), new Vector3Dd(0, -1, 0)],
        ParametricCurve.HERMITE,
    );
    return contour;
}

function fergusonPatch(): ParametricBiCubicPatch {
    const patch = new ParametricBiCubicPatch();
    patch.buildFergusonPatch(editorContour());
    patch.setApproximationSteps(20);
    return patch;
}

describe("ParametricBiCubicPatchPersistenceTest", () => {
    it("given_fergusonPatch_when_writingAnIndentedFileAndReadingItBack_then_evaluatesTheSame", () => {
        // 1. Arrange
        const patch = fergusonPatch();
        const document = newDocument();
        const element = throughIndentedText(ParametricBiCubicPatchPersistence.toElement(patch, document), document);

        // Action
        const read = ParametricBiCubicPatchPersistence.nodeToParametricBiCubicPatch(element);

        // Assert
        expect(read.getType()).toBe(ParametricBiCubicPatch.FERGUSON);
        expect(read.getApproximationSteps()).toBe(20);
        expect(read.getContourCurve()!.getPointSize()).toBe(4);
        for (let i = 0; i <= 4; i++) {
            for (let j = 0; j <= 4; j++) {
                expect(read.evaluate(i / 4.0, j / 4.0).equals(patch.evaluate(i / 4.0, j / 4.0))).toBe(true);
            }
        }
    });

    it("given_patch_when_writing_then_hasItsAttributesAndContour", () => {
        // 1. Arrange
        const patch = fergusonPatch();

        // Action
        const element = ParametricBiCubicPatchPersistence.toElement(patch, newDocument());

        // Assert
        expect(element.nodeName).toBe("ParametricBiCubicPatch");
        expect(element.getAttribute("type")).toBe("7");
        expect(element.getAttribute("approximationSteps")).toBe("20");
        expect(element.childNodes.length).toBe(1);
        expect(element.firstChild!.nodeName).toBe("ParametricCurve");
    });

    it("given_patchOfAnotherType_when_reading_then_setsItsContourAndType", () => {
        // 1. Arrange
        const element = parse(
            '<ParametricBiCubicPatch type="4">\n' +
                "  <ParametricCurve>\n" +
                '    <Point type="2"><Vector3Dd>1 2 3</Vector3Dd></Point>\n' +
                "  </ParametricCurve>\n" +
                "</ParametricBiCubicPatch>\n",
        );

        // Action
        const read = ParametricBiCubicPatchPersistence.nodeToParametricBiCubicPatch(element);

        // Assert
        expect(read.getType()).toBe(ParametricCurve.HERMITE);
        expect(read.getApproximationSteps()).toBe(new ParametricBiCubicPatch().getApproximationSteps());
        expect(read.getContourCurve()!.getPoint(0)).toHaveLength(1);
        expect(
            read
                .getContourCurve()!
                .getPoint(0)![0]!
                .equals(new Vector3Dd(1, 2, 3)),
        ).toBe(true);
    });

    it("given_bezierPatch_when_writing_then_throwsXmlException", () => {
        // 1. Arrange
        const points: Vector3Dd[][] = [];
        for (let i = 0; i < 4; i++) {
            points.push([]);
            for (let j = 0; j < 4; j++) {
                points[i]!.push(new Vector3Dd(i, j, 0));
            }
        }
        const patch = new ParametricBiCubicPatch();
        patch.buildBezierPatch(points);

        // Action + Assert
        expect(() => ParametricBiCubicPatchPersistence.toElement(patch, newDocument())).toThrow(XmlException);
    });

    it.each([
        "<ParametricCurve/>",
        "<ParametricBiCubicPatch><ParametricCurve/></ParametricBiCubicPatch>",
        '<ParametricBiCubicPatch type="x"><ParametricCurve/></ParametricBiCubicPatch>',
        '<ParametricBiCubicPatch type="7" approximationSteps="x"><ParametricCurve/></ParametricBiCubicPatch>',
        '<ParametricBiCubicPatch type="7"> </ParametricBiCubicPatch>',
        '<ParametricBiCubicPatch type="7"><ParametricCurve/></ParametricBiCubicPatch>',
        '<ParametricBiCubicPatch type="7"><ParametricCurve>' +
            '<Point type="4"><Vector3Dd>0 0 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd><Vector3Dd>1 0 0</Vector3Dd></Point>' +
            '<Point type="4"><Vector3Dd>1 0 0</Vector3Dd><Vector3Dd>1 0 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd></Point>' +
            '<Point type="4"><Vector3Dd>1 1 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd><Vector3Dd>-1 0 0</Vector3Dd></Point>' +
            '<Point type="4"><Vector3Dd>0 1 0</Vector3Dd></Point>' +
            "</ParametricCurve></ParametricBiCubicPatch>",
        '<ParametricBiCubicPatch type="4"><ParametricCurve><Point/></ParametricCurve></ParametricBiCubicPatch>',
    ])("given_malformedPatch_when_reading_then_throwsXmlException %s", (text) => {
        // 1. Arrange
        const element = parse(text);

        // Action + Assert
        expect(() => ParametricBiCubicPatchPersistence.nodeToParametricBiCubicPatch(element)).toThrow(XmlException);
    });
});
