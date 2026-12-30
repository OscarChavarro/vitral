// Port of
// java/base/src/test/vsdk/toolkit/io/geometry/ParametricCurvePersistenceTest.java.
// The documents are the minimal DOM of XmlTestDocuments (Node has no DOM).
import { describe, expect, it } from "vitest";
import type { Element } from "org/w3c/dom/Element.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { ParametricCurve } from "vsdk/toolkit/environment/geometry/curve/ParametricCurve.js";
import { XmlException } from "vsdk/toolkit/io/XmlException.js";
import { ParametricCurvePersistence } from "vsdk/toolkit/io/geometry/ParametricCurvePersistence.js";
import { newDocument, parse, throughIndentedText } from "./XmlTestDocuments.js";

/** A curve with a point of each number of vectors, and a break */
function curve(): ParametricCurve {
    const result = new ParametricCurve();
    result.setApproximationSteps(20);
    result.addPoint([new Vector3Dd(0, 0, 0)], ParametricCurve.CORNER);
    result.addPoint([new Vector3Dd(2, 0, 0), new Vector3Dd(1, 2, 0)], ParametricCurve.QUAD);
    result.addPoint(null, ParametricCurve.BREAK);
    result.addPoint(
        [new Vector3Dd(0.1, -2.5, 1.0e-7), new Vector3Dd(1, 1, 1), new Vector3Dd(-3, 0.3, 4)],
        ParametricCurve.BEZIER,
    );
    return result;
}

function expectSameCurve(read: ParametricCurve, expected: ParametricCurve): void {
    expect(read.getApproximationSteps()).toBe(expected.getApproximationSteps());
    expect(read.getTypes()).toEqual(expected.getTypes());
    expect(read.getPointSize()).toBe(expected.getPointSize());
    for (let i = 0; i < expected.getPointSize(); i++) {
        const a = read.getPoint(i);
        const b = expected.getPoint(i);
        expect(a === null, `point ${i}`).toBe(b === null);
        expect(a?.length, `point ${i}`).toBe(b?.length);
        for (let j = 0; a !== null && b !== null && j < b.length; j++) {
            expect(a[j]!.equals(b[j]!), `point ${i}`).toBe(true);
        }
    }
}

describe("ParametricCurvePersistenceTest", () => {
    it("given_curve_when_writing_then_hasAPointElementWithTheVectorsOfEachPoint", () => {
        // 1. Arrange
        const document = newDocument();

        // Action
        const element = ParametricCurvePersistence.toElement(curve(), document);

        // Assert
        expect(element.nodeName).toBe("ParametricCurve");
        expect(element.getAttribute("approximationSteps")).toBe("20");
        const points = element.childNodes;
        expect(points.length).toBe(4);
        const types = ["2", "3", "1", "5"];
        const vectors = [
            ["0.0 0.0 0.0"],
            ["2.0 0.0 0.0", "1.0 2.0 0.0"],
            [],
            ["0.1 -2.5 1.0E-7", "1.0 1.0 1.0", "-3.0 0.3 4.0"],
        ];
        for (let i = 0; i < 4; i++) {
            const point = points.item(i) as Element;
            expect(point.nodeName).toBe("Point");
            expect(point.getAttribute("type")).toBe(types[i]);
            const children = point.childNodes;
            expect(children.length).toBe(vectors[i]!.length);
            for (let j = 0; j < vectors[i]!.length; j++) {
                expect(children.item(j)!.nodeName).toBe("Vector3Dd");
                expect(children.item(j)!.textContent).toBe(vectors[i]![j]);
            }
        }
    });

    it("given_elementJustWritten_when_reading_then_hasTheSameCurve", () => {
        // 1. Arrange
        const written = curve();
        const element = ParametricCurvePersistence.toElement(written, newDocument());

        // Action
        const read = ParametricCurvePersistence.nodeToParametricCurve(element);

        // Assert
        expectSameCurve(read, written);
    });

    it("given_indentedFile_when_reading_then_hasTheSameCurve", () => {
        // 1. Arrange
        const written = curve();
        const document = newDocument();
        const element = throughIndentedText(ParametricCurvePersistence.toElement(written, document), document);

        // Action
        const read = ParametricCurvePersistence.nodeToParametricCurve(element);

        // Assert
        expectSameCurve(read, written);
    });

    it("given_fileWithCommentsAndSpaces_when_reading_then_readsItsPoints", () => {
        // 1. Arrange
        const element = parse(
            "<ParametricCurve>\n" +
                "  <!-- the first corner -->\n" +
                '  <Point type=" 2 ">\n' +
                "    <Vector3Dd>\n      1  2\t3\n    </Vector3Dd>\n" +
                "  </Point>\n" +
                '  <Point type="2"><Vector3Dd>4 5 6</Vector3Dd></Point>\n' +
                "</ParametricCurve>\n",
        );

        // Action
        const read = ParametricCurvePersistence.nodeToParametricCurve(element);

        // Assert
        expect(read.getApproximationSteps()).toBe(new ParametricCurve().getApproximationSteps());
        expect(read.getPointSize()).toBe(2);
        expect(read.getPoint(0)).toHaveLength(1);
        expect(read.getPoint(0)![0]!.equals(new Vector3Dd(1, 2, 3))).toBe(true);
        expect(read.getPoint(1)).toHaveLength(1);
        expect(read.getPoint(1)![0]!.equals(new Vector3Dd(4, 5, 6))).toBe(true);
    });

    it.each([
        "<Curve/>",
        '<ParametricCurve approximationSteps="many"/>',
        "<ParametricCurve><Point><Vector3Dd>1 2 3</Vector3Dd></Point></ParametricCurve>",
        '<ParametricCurve><Point type="x"/></ParametricCurve>',
        '<ParametricCurve><Point type="2"><Vector3Dd>1 2</Vector3Dd></Point></ParametricCurve>',
        '<ParametricCurve><Point type="2"><Vector3Dd>1 2 3 4</Vector3Dd></Point></ParametricCurve>',
        '<ParametricCurve><Point type="2"><Vector3Dd>1 2 z</Vector3Dd></Point></ParametricCurve>',
        '<ParametricCurve><Point type="2"><Vector3Dd/></Point></ParametricCurve>',
    ])("given_malformedCurve_when_reading_then_throwsXmlException %s", (text) => {
        // 1. Arrange
        const element = parse(text);

        // Action + Assert
        expect(() => ParametricCurvePersistence.nodeToParametricCurve(element)).toThrow(XmlException);
    });
});
