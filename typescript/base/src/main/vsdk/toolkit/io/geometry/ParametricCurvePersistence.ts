import { Double } from "../../../../java/lang/Double.js";
import { ArrayIndexOutOfBoundsException } from "../../../../java/lang/ArrayIndexOutOfBoundsException.js";
import { Integer } from "../../../../java/lang/Integer.js";
import { NullPointerException } from "../../../../java/lang/NullPointerException.js";
import { Pattern } from "../../../../java/util/regex/Pattern.js";
import type { Document } from "../../../../org/w3c/dom/Document.js";
import type { Element } from "../../../../org/w3c/dom/Element.js";
import type { NamedNodeMap } from "../../../../org/w3c/dom/NamedNodeMap.js";
import type { Node } from "../../../../org/w3c/dom/Node.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import { ParametricCurve } from "../../environment/geometry/curve/ParametricCurve.js";
import { PersistenceElement } from "../PersistenceElement.js";
import { XmlException } from "../XmlException.js";

/**
Port of `vsdk.toolkit.io.geometry.ParametricCurvePersistence`, over the W3C
DOM interfaces (`org.w3c.dom` maps to the standard DOM types). Java's
`getNodeName()`, `getAttributes()`, `getNodeValue()`, `getLocalName()`,
`getChildNodes()` and `setTextContent()` are the DOM properties of the same
names. A non-element node has no `attributes` in the DOM, where Java answers
null. Java catches a `TransformerFactoryConfigurationError` in `toElement`,
which no DOM call throws; that catch has no counterpart.
*/
export class ParametricCurvePersistence extends PersistenceElement {
    public static readonly rootName = "ParametricCurve";
    private static readonly nodesNames: readonly string[] = ["Point", "Vector3Dd"];
    private static readonly curveAttributesNames: readonly string[] = ["approximationSteps"];
    private static readonly pointAttributesNames: readonly string[] = ["type"];
    private static readonly SPACE = Pattern.compile(" ");

    /** Java's `Node.getAttributes()`: null for a node that is not an element. */
    public static attributesOf(node: Node): NamedNodeMap | null {
        return (node as Partial<Element>).attributes ?? null;
    }

    /** Java's `String.trim()`: removes the code units up to U+0020. */
    private static javaTrim(text: string): string {
        let start = 0;
        let end = text.length;
        while (start < end && text.charCodeAt(start) <= 0x20) start++;
        while (end > start && text.charCodeAt(end - 1) <= 0x20) end--;
        return text.substring(start, end);
    }

    /** A Java dereference of a possibly null reference. */
    private static deref<T>(value: T | null | undefined): T {
        if (value === null || value === undefined) {
            throw new NullPointerException();
        }
        return value;
    }

    public static nodeToParametricCurve(nodeRoot: Node): ParametricCurve {
        if (nodeRoot.nodeName !== ParametricCurvePersistence.rootName) {
            throw new XmlException("The node no is a curve ");
        }
        const curve = new ParametricCurve();
        let atts = ParametricCurvePersistence.attributesOf(nodeRoot);
        if (atts !== null) {
            let atributo: Node | null;
            atributo = atts.getNamedItem(ParametricCurvePersistence.curveAttributesNames[0]!);
            if (atributo !== null) {
                const approximationSteps = ParametricCurvePersistence.deref(atributo.nodeValue);
                if ("" !== approximationSteps) {
                    curve.setApproximationSteps(Integer.parseInt(approximationSteps));
                }
            }
        }

        const nodeList = nodeRoot.childNodes;
        for (let i = 0; i < nodeList.length; i++) {
            let nodo: Node;
            nodo = nodeList.item(i)!;
            const subNodos = nodo.childNodes;
            const v3: (Vector3Dd | null)[] = [null, null, null];
            let pos = 0;
            for (let j = 0; j < subNodos.length; j++) {
                const subNodo = subNodos.item(j)!;
                const localName = (subNodo as Partial<Element>).localName ?? null;
                if (localName !== null && localName === ParametricCurvePersistence.nodesNames[1]) {
                    const subNodo2 = ParametricCurvePersistence.deref(subNodo.firstChild);
                    const coors = ParametricCurvePersistence.SPACE.split(
                        ParametricCurvePersistence.javaTrim(ParametricCurvePersistence.deref(subNodo2.nodeValue)),
                    );
                    if (pos >= v3.length) {
                        throw new ArrayIndexOutOfBoundsException(
                            "Index " + pos + " out of bounds for length " + v3.length,
                        );
                    }
                    v3[pos] = new Vector3Dd(
                        Double.parseDouble(ParametricCurvePersistence.at(coors, 0)),
                        Double.parseDouble(ParametricCurvePersistence.at(coors, 1)),
                        Double.parseDouble(ParametricCurvePersistence.at(coors, 2)),
                    );
                    pos++;
                }
            }
            atts = ParametricCurvePersistence.attributesOf(nodo);
            if (atts !== null) {
                const atributo = ParametricCurvePersistence.deref(
                    atts.getNamedItem(ParametricCurvePersistence.pointAttributesNames[0]!),
                );
                const type = ParametricCurvePersistence.deref(atributo.nodeValue);
                if ("" !== type) {
                    curve.addPoint(v3 as Vector3Dd[], Integer.parseInt(type));
                }
            }
        }
        return curve;
    }

    /** A Java array read, with its bounds check. */
    private static at(values: string[], index: number): string {
        if (index >= values.length) {
            throw new ArrayIndexOutOfBoundsException("Index " + index + " out of bounds for length " + values.length);
        }
        return values[index]!;
    }

    public static toElement(curve: ParametricCurve, document: Document): Element {
        const nodeCurve = document.createElement(ParametricCurvePersistence.rootName);
        nodeCurve.setAttribute(ParametricCurvePersistence.curveAttributesNames[0]!, "" + curve.getApproximationSteps());
        for (let i = 0; i < curve.getPointSize(); i++) {
            const ePoint = document.createElement(ParametricCurvePersistence.nodesNames[0]!);
            ePoint.setAttribute(ParametricCurvePersistence.pointAttributesNames[0]!, curve.types[i]! + "");
            const v3 = ParametricCurvePersistence.deref(curve.getPoint(i));
            for (let j = 0; j < v3.length; j++) {
                const eVector = document.createElement(ParametricCurvePersistence.nodesNames[1]!);
                const v = ParametricCurvePersistence.deref(v3[j]);
                eVector.textContent =
                    Double.toString(v.x()) + " " + Double.toString(v.y()) + " " + Double.toString(v.z());
                ePoint.appendChild(eVector);
            }
            nodeCurve.appendChild(ePoint);
        }
        return nodeCurve;
    }
}
