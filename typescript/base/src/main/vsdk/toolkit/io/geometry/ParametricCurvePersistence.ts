import { Double } from "../../../../java/lang/Double.js";
import { Integer } from "../../../../java/lang/Integer.js";
import { NumberFormatException } from "../../../../java/lang/NumberFormatException.js";
import type { Document } from "../../../../org/w3c/dom/Document.js";
import type { Element } from "../../../../org/w3c/dom/Element.js";
import type { Node } from "../../../../org/w3c/dom/Node.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { ParametricCurve } from "../../environment/geometry/curve/ParametricCurve.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { XmlException } from "../XmlException.js";

/** The DOM `Node.ELEMENT_NODE`, which is not a global outside browsers. */
const ELEMENT_NODE = 1;

/**
Port of `vsdk.toolkit.io.geometry.ParametricCurvePersistence`, over the W3C
DOM interfaces (`org.w3c.dom` maps to the standard DOM types; Java's
`getNodeName()`, `getChildNodes()` and `getTextContent()` are the DOM
properties of the same names).

XML persistence of a `ParametricCurve`:
<pre>
&lt;ParametricCurve approximationSteps="12"&gt;
  &lt;Point type="4"&gt;
    &lt;Vector3Dd&gt;0.0 0.0 0.0&lt;/Vector3Dd&gt; ...
  &lt;/Point&gt; ...
&lt;/ParametricCurve&gt;
</pre>
Each `Point` has the type of the point and its vectors, as many as the point
has (none for a `BREAK`, whose vectors are null). Nodes that are not
elements, like the white space of an indented file, are skipped. The element
names are compared with `nodeName`, so the nodes may come from any document,
namespace aware or not.
*/
export class ParametricCurvePersistence extends FilePersistenceElement {
    public static readonly rootName = "ParametricCurve";
    private static readonly POINT = "Point";
    private static readonly VECTOR = "Vector3Dd";
    private static readonly APPROXIMATION_STEPS = "approximationSteps";
    private static readonly TYPE = "type";

    /**
    @param nodeRootRef a `ParametricCurve` element
    @return a new curve with the points of the element
    @throws XmlException if the node is not a curve, or an attribute or a
    vector is malformed
    */
    /// BORROW: `nodeRootRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static nodeToParametricCurve(nodeRootRef: Node | null): ParametricCurve {
        if (!ParametricCurvePersistence.isElement(nodeRootRef, ParametricCurvePersistence.rootName)) {
            throw new XmlException("The node is not a curve");
        }
        /// BORROW: parameter `nodeRootRef`; valid in this function
        const curveElementRef = nodeRootRef as Element;
        /// OWN: returned to the caller
        const curve = new ParametricCurve();
        if (curveElementRef.hasAttribute(ParametricCurvePersistence.APPROXIMATION_STEPS)) {
            curve.setApproximationSteps(
                ParametricCurvePersistence.integerAttribute(
                    curveElementRef,
                    ParametricCurvePersistence.APPROXIMATION_STEPS,
                ),
            );
        }

        /// BORROW: element of `pointsRef`; valid in this function
        for (const pointRef of ParametricCurvePersistence.childElements(
            curveElementRef,
            ParametricCurvePersistence.POINT,
        )) {
            if (!pointRef.hasAttribute(ParametricCurvePersistence.TYPE)) {
                throw new XmlException("A point has no type");
            }
            const type = ParametricCurvePersistence.integerAttribute(pointRef, ParametricCurvePersistence.TYPE);
            const vectorElements = ParametricCurvePersistence.childElements(
                pointRef,
                ParametricCurvePersistence.VECTOR,
            );
            let vectors: Vector3Dd[] | null = null;
            if (vectorElements.length > 0) {
                vectors = vectorElements.map((element) => ParametricCurvePersistence.toVector(element));
            }
            curve.addPoint(vectors, type);
        }
        return curve;
    }

    /**
    @param curveRef curve to write
    @param documentRef document that creates the nodes
    @return a new `ParametricCurve` element, not yet in the document
    */
    /// BORROW: `curveRef`, `documentRef`: valid during the call
    /// OWN (return): new element without parent; the caller owns it, or appends it to a node
    public static toElement(curveRef: ParametricCurve, documentRef: Document): Element {
        /// OWN: returned to the caller
        const curveElement = documentRef.createElement(ParametricCurvePersistence.rootName);
        curveElement.setAttribute(
            ParametricCurvePersistence.APPROXIMATION_STEPS,
            "" + curveRef.getApproximationSteps(),
        );
        for (let i = 0; i < curveRef.getPointSize(); i++) {
            /// OWN: released at the end of this function
            const point = documentRef.createElement(ParametricCurvePersistence.POINT);
            point.setAttribute(ParametricCurvePersistence.TYPE, "" + curveRef.getTypes()[i]!);
            const vectors = curveRef.getPoint(i);
            for (let j = 0; vectors !== null && j < vectors.length; j++) {
                /// OWN: released at the end of this function
                const vector = documentRef.createElement(ParametricCurvePersistence.VECTOR);
                const v = vectors[j]!;
                vector.textContent =
                    Double.toString(v.x()) + " " + Double.toString(v.y()) + " " + Double.toString(v.z());
                point.appendChild(vector);
            }
            curveElement.appendChild(point);
        }
        return curveElement;
    }

    /** True when the node is an element with the name. */
    /// BORROW: `nodeRef`: valid during the call
    public static isElement(nodeRef: Node | null, name: string): boolean {
        return nodeRef !== null && nodeRef.nodeType === ELEMENT_NODE && nodeRef.nodeName === name;
    }

    /** The child elements of the element with the name, in order. */
    /// BORROW: `parentRef`: valid during the call
    public static childElements(parentRef: Element, name: string): Element[] {
        const children: Element[] = [];
        const nodes = parentRef.childNodes;
        for (let i = 0; i < nodes.length; i++) {
            const node = nodes.item(i);
            if (ParametricCurvePersistence.isElement(node, name)) {
                children.push(node as Element);
            }
        }
        return children;
    }

    /**
    The value of an attribute of the element as an integer.
    @throws XmlException if it is not an integer
    */
    /// BORROW: `elementRef`: valid during the call
    public static integerAttribute(elementRef: Element, name: string): number {
        const value = ParametricCurvePersistence.javaTrim(elementRef.getAttribute(name) ?? "");
        try {
            return Integer.parseInt(value);
        } catch (e) {
            if (e instanceof NumberFormatException) {
                throw new XmlException("The attribute " + name + ' "' + value + '" is not an integer', e);
            }
            throw e;
        }
    }

    /**
    The vector of a `Vector3Dd` element: three numbers separated by white
    space.
    @throws XmlException if it has not three numbers
    */
    /// BORROW: `elementRef`: valid during the call
    private static toVector(elementRef: Element): Vector3Dd {
        const text = ParametricCurvePersistence.javaTrim(elementRef.textContent ?? "");
        // Java's split("\\s+") of a trimmed text (Java's \\s has U+000B)
        // eslint-disable-next-line no-control-regex
        const coordinates = text.split(/[ \t\n\x0B\f\r]+/);
        if (coordinates.length !== 3) {
            throw new XmlException('The vector "' + text + '" has not three coordinates');
        }
        try {
            return new Vector3Dd(
                Double.parseDouble(coordinates[0]!),
                Double.parseDouble(coordinates[1]!),
                Double.parseDouble(coordinates[2]!),
            );
        } catch (e) {
            if (e instanceof NumberFormatException) {
                throw new XmlException('The vector "' + text + '" is malformed', e);
            }
            throw e;
        }
    }

    /** Java's `String.trim()`: removes the code units up to U+0020. */
    private static javaTrim(text: string): string {
        let start = 0;
        let end = text.length;
        while (start < end && text.charCodeAt(start) <= 0x20) start++;
        while (end > start && text.charCodeAt(end - 1) <= 0x20) end--;
        return text.substring(start, end);
    }
}
