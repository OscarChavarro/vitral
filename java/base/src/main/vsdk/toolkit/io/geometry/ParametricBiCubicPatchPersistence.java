package vsdk.toolkit.io.geometry;

import java.util.ArrayList;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;

import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.surface.ParametricBiCubicPatch;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.XmlException;

/**
XML persistence of a `ParametricBiCubicPatch` defined by a contour curve:
<pre>
&lt;ParametricBiCubicPatch approximationSteps="12" type="7"&gt;
  &lt;ParametricCurve ...&gt; ... &lt;/ParametricCurve&gt;
&lt;/ParametricBiCubicPatch&gt;
</pre>
(see `ParametricCurvePersistence`). A patch of control mesh, like a Bezier
patch, has no contour and can not be written. A `FERGUSON` patch is built
from its contour when read, so it can be evaluated; for the other types the
contour and the type are only set.
*/
public class ParametricBiCubicPatchPersistence extends FilePersistenceElement {
    public static final String rootName = "ParametricBiCubicPatch";
    private static final String TYPE = "type";
    private static final String APPROXIMATION_STEPS = "approximationSteps";

    /**
    @param nodeRootRef a `ParametricBiCubicPatch` element
    @return a new patch with the type, the approximation steps and the
    contour curve of the element
    @throws XmlException if the node is not a patch, it has no type or no
    contour curve, the contour of a Ferguson patch has not its 4 points, or
    something in it is malformed
    */
    /// BORROW: `nodeRootRef`: valid during the call.
    /// OWN (return): new patch; the caller holds it, and its contour curve, which the patch does
    /// not release.
    public static ParametricBiCubicPatch nodeToParametricBiCubicPatch(Node
        nodeRootRef) throws XmlException {
        if ( !ParametricCurvePersistence.isElement(nodeRootRef, rootName) ) {
            throw new XmlException("The node is not a patch");
        }
        /// BORROW: parameter `nodeRootRef`; valid in this method.
        Element patchElementRef = (Element)nodeRootRef;
        if ( !patchElementRef.hasAttribute(TYPE) ) {
            throw new XmlException("The patch has no type");
        }
        int type = ParametricCurvePersistence.integerAttribute(patchElementRef,
                                                               TYPE);
        ArrayList<Element> curves = ParametricCurvePersistence.childElements(
            patchElementRef, ParametricCurvePersistence.rootName);
        if ( curves.isEmpty() ) {
            throw new XmlException("The patch has no contour curve");
        }
        /// OWN: handed to the new patch (`contourCurve`).
        ParametricCurve contour =
            ParametricCurvePersistence.nodeToParametricCurve(curves.get(0));

        /// OWN: used only in this method, returned to the caller.
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        int approximationSteps = patch.getApproximationSteps();
        if ( patchElementRef.hasAttribute(APPROXIMATION_STEPS) ) {
            approximationSteps = ParametricCurvePersistence.integerAttribute(
                patchElementRef, APPROXIMATION_STEPS);
        }
        if ( type == ParametricBiCubicPatch.FERGUSON ) {
            checkFergusonContour(contour);
            patch.buildFergusonPatch(contour);
        }
        else {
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
    /// BORROW: `contourRef`: valid during the call.
    private static void checkFergusonContour(ParametricCurve contourRef)
        throws XmlException
    {
        if ( contourRef.getPointSize() < 4 ) {
            throw new XmlException(
                "The contour of a Ferguson patch has less than 4 points");
        }
        for ( int i = 0; i < 4; i++ ) {
            if ( contourRef.getPoint(i) == null ||
                 contourRef.getPoint(i).length < 3 ) {
                throw new XmlException("The point " + i + " of the contour" +
                    " of a Ferguson patch has not 3 vectors");
            }
        }
    }

    /**
    @param patchRef patch to write
    @param documentRef document that creates the nodes
    @return a new `ParametricBiCubicPatch` element, not yet in the document
    @throws XmlException if the patch has no contour curve
    */
    /// BORROW: `patchRef`, `documentRef`: valid during the call.
    /// OWN (return): new element without parent; the caller holds it or appends it to a node.
    public static Element toElement(ParametricBiCubicPatch patchRef,
                                    Document documentRef) throws XmlException {
        if ( patchRef.getContourCurve() == null ) {
            throw new XmlException("The patch has no contour curve");
        }
        /// OWN: returned to the caller.
        Element patchElement = documentRef.createElement(rootName);
        patchElement.setAttribute(APPROXIMATION_STEPS,
                                  "" + patchRef.getApproximationSteps());
        patchElement.setAttribute(TYPE, "" + patchRef.getType());
        patchElement.appendChild(ParametricCurvePersistence.toElement(
            patchRef.getContourCurve(), documentRef));
        return patchElement;
    }
}
