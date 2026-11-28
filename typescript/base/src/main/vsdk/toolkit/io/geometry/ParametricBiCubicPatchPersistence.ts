import { Integer } from "../../../../java/lang/Integer.js";
import type { Document } from "../../../../org/w3c/dom/Document.js";
import type { Element } from "../../../../org/w3c/dom/Element.js";
import type { Node } from "../../../../org/w3c/dom/Node.js";
import { NullPointerException } from "../../../../java/lang/NullPointerException.js";
import { ParametricBiCubicPatch } from "../../environment/geometry/surface/ParametricBiCubicPatch.js";
import { PersistenceElement } from "../PersistenceElement.js";
import { XmlException } from "../XmlException.js";
import { ParametricCurvePersistence } from "./ParametricCurvePersistence.js";

/**
Port of `vsdk.toolkit.io.geometry.ParametricBiCubicPatchPersistence`, over
the W3C DOM interfaces (see `ParametricCurvePersistence`). Java keeps
`rootName` as a mutable public static; it is a static property here too.
*/
export class ParametricBiCubicPatchPersistence extends PersistenceElement {
    public static rootName = "ParametricBiCubicPatch";
    private static patchAttributesNames: string[] = ["type", "approximationSteps"];

    /**
    @throws XmlException when the node is not a patch, or its first child is
    not a curve
    */
    public static nodeToParametricBiCubicPatch(nodeRoot: Node): ParametricBiCubicPatch | null {
        if (nodeRoot.nodeName !== ParametricBiCubicPatchPersistence.rootName) {
            throw new XmlException("The node no is a patch ");
        }
        let patch: ParametricBiCubicPatch | null = null;
        const atts = ParametricCurvePersistence.attributesOf(nodeRoot);
        if (atts !== null) {
            let atributo: Node | null;
            atributo = atts.getNamedItem(ParametricBiCubicPatchPersistence.patchAttributesNames[0]!);
            if (atributo !== null) {
                const type = ParametricBiCubicPatchPersistence.deref(atributo.nodeValue);
                if ("" !== type) {
                    patch = new ParametricBiCubicPatch();
                    patch.setType(Integer.parseInt(type));
                    atributo = atts.getNamedItem(ParametricBiCubicPatchPersistence.patchAttributesNames[1]!);
                    if (atributo !== null) {
                        const approximationSteps = ParametricBiCubicPatchPersistence.deref(atributo.nodeValue);
                        if ("" !== approximationSteps) {
                            patch.setApproximationSteps(Integer.parseInt(approximationSteps));
                        }
                    }
                    const nodeList = nodeRoot.childNodes;
                    // patch.contourCurve = the first curve node
                    for (let i = 0; i < nodeList.length; i++) {
                        const nodeCurve = nodeList.item(i)!;
                        patch.contourCurve = ParametricCurvePersistence.nodeToParametricCurve(nodeCurve);
                        if (patch.contourCurve !== null) {
                            break;
                        }
                    }
                }
            }
        }
        return patch;
        // Se usan los errores de SAX
    }

    public static toElement(patch: ParametricBiCubicPatch, document: Document): Element {
        const nodeRoot = document.createElement(ParametricBiCubicPatchPersistence.rootName);
        nodeRoot.setAttribute(
            ParametricBiCubicPatchPersistence.patchAttributesNames[1]!,
            "" + patch.getApproximationSteps(),
        );
        nodeRoot.setAttribute(ParametricBiCubicPatchPersistence.patchAttributesNames[0]!, "" + patch.getType());
        let eCurve: Element;
        eCurve = ParametricCurvePersistence.toElement(
            ParametricBiCubicPatchPersistence.deref(patch.contourCurve),
            document,
        );
        nodeRoot.appendChild(eCurve);
        return nodeRoot;
    }

    private static deref<T>(value: T | null | undefined): T {
        if (value === null || value === undefined) {
            throw new NullPointerException();
        }
        return value;
    }
}
