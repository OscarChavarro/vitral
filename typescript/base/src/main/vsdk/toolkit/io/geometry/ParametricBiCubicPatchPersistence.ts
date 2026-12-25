import type { Document } from "../../../../org/w3c/dom/Document.js";
import type { Element } from "../../../../org/w3c/dom/Element.js";
import type { Node } from "../../../../org/w3c/dom/Node.js";
import type { ParametricCurve } from "../../environment/geometry/curve/ParametricCurve.js";
import { ParametricBiCubicPatch } from "../../environment/geometry/surface/ParametricBiCubicPatch.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { XmlException } from "../XmlException.js";
import { ParametricCurvePersistence } from "./ParametricCurvePersistence.js";

/**
Port of `vsdk.toolkit.io.geometry.ParametricBiCubicPatchPersistence`, over
the W3C DOM interfaces (see `ParametricCurvePersistence`).

XML persistence of a `ParametricBiCubicPatch` defined by a contour curve:
<pre>
&lt;ParametricBiCubicPatch approximationSteps="12" type="7"&gt;
  &lt;ParametricCurve ...&gt; ... &lt;/ParametricCurve&gt;
&lt;/ParametricBiCubicPatch&gt;
</pre>
A patch of control mesh, like a Bezier patch, has no contour and can not be
written. A `FERGUSON` patch is built from its contour when read, so it can
be evaluated; for the other types the contour and the type are only set.
*/
export class ParametricBiCubicPatchPersistence extends FilePersistenceElement {
    public static readonly rootName = "ParametricBiCubicPatch";
    private static readonly TYPE = "type";
    private static readonly APPROXIMATION_STEPS = "approximationSteps";

    /**
    @param nodeRootRef a `ParametricBiCubicPatch` element
    @return a new patch with the type, the approximation steps and the
    contour curve of the element
    @throws XmlException if the node is not a patch, it has no type or no
    contour curve, the contour of a Ferguson patch has not its 4 points, or
    something in it is malformed
    */
    /// BORROW: `nodeRootRef`: valid during the call
    /// OWN (return): new patch; the caller owns it, and its contour curve, which stays with its owner
    public static nodeToParametricBiCubicPatch(nodeRootRef: Node | null): ParametricBiCubicPatch {
        if (!ParametricCurvePersistence.isElement(nodeRootRef, ParametricBiCubicPatchPersistence.rootName)) {
            throw new XmlException("The node is not a patch");
        }
        /// BORROW: parameter `nodeRootRef`; valid in this function
        const patchElementRef = nodeRootRef as Element;
        if (!patchElementRef.hasAttribute(ParametricBiCubicPatchPersistence.TYPE)) {
            throw new XmlException("The patch has no type");
        }
        const type = ParametricCurvePersistence.integerAttribute(
            patchElementRef,
            ParametricBiCubicPatchPersistence.TYPE,
        );
        const curves = ParametricCurvePersistence.childElements(patchElementRef, ParametricCurvePersistence.rootName);
        if (curves.length === 0) {
            throw new XmlException("The patch has no contour curve");
        }
        /// OWN: handed to `patch`, which owns it from then on
        const contour = ParametricCurvePersistence.nodeToParametricCurve(curves[0]!);

        /// OWN: returned to the caller
        const patch = new ParametricBiCubicPatch();
        let approximationSteps = patch.getApproximationSteps();
        if (patchElementRef.hasAttribute(ParametricBiCubicPatchPersistence.APPROXIMATION_STEPS)) {
            approximationSteps = ParametricCurvePersistence.integerAttribute(
                patchElementRef,
                ParametricBiCubicPatchPersistence.APPROXIMATION_STEPS,
            );
        }
        if (type === ParametricBiCubicPatch.FERGUSON) {
            ParametricBiCubicPatchPersistence.checkFergusonContour(contour);
            patch.buildFergusonPatch(contour);
        } else {
            patch.setContourCurve(contour);
            patch.setType(type);
        }
        patch.setApproximationSteps(approximationSteps);
        return patch;
    }

    /**
    A Ferguson patch takes the position and the two tangents of the first
    four points of its contour.
    @throws XmlException if the contour has not them
    */
    /// BORROW: `contourRef`: valid during the call
    private static checkFergusonContour(contourRef: ParametricCurve): void {
        if (contourRef.getPointSize() < 4) {
            throw new XmlException("The contour of a Ferguson patch has less than 4 points");
        }
        for (let i = 0; i < 4; i++) {
            const point = contourRef.getPoint(i);
            if (point === null || point.length < 3) {
                throw new XmlException("The point " + i + " of the contour of a Ferguson patch has not 3 vectors");
            }
        }
    }

    /**
    @param patchRef patch to write
    @param documentRef document that creates the nodes
    @return a new `ParametricBiCubicPatch` element, not yet in the document
    @throws XmlException if the patch has no contour curve
    */
    /// BORROW: `patchRef`, `documentRef`: valid during the call
    /// OWN (return): new element without parent; the caller owns it, or appends it to a node
    public static toElement(patchRef: ParametricBiCubicPatch, documentRef: Document): Element {
        if (patchRef.getContourCurve() === null) {
            throw new XmlException("The patch has no contour curve");
        }
        /// OWN: returned to the caller
        const patchElement = documentRef.createElement(ParametricBiCubicPatchPersistence.rootName);
        patchElement.setAttribute(
            ParametricBiCubicPatchPersistence.APPROXIMATION_STEPS,
            "" + patchRef.getApproximationSteps(),
        );
        patchElement.setAttribute(ParametricBiCubicPatchPersistence.TYPE, "" + patchRef.getType());
        patchElement.appendChild(ParametricCurvePersistence.toElement(patchRef.getContourCurve()!, documentRef));
        return patchElement;
    }
}
