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
    @param nodeRoot a `ParametricBiCubicPatch` element
    @return a new patch with the type, the approximation steps and the
    contour curve of the element
    @throws XmlException if the node is not a patch, it has no type or no
    contour curve, the contour of a Ferguson patch has not its 4 points, or
    something in it is malformed
    */
    public static ParametricBiCubicPatch nodeToParametricBiCubicPatch(Node
        nodeRoot) throws XmlException {
        if ( !ParametricCurvePersistence.isElement(nodeRoot, rootName) ) {
            throw new XmlException("The node is not a patch");
        }
        Element patchElement = (Element)nodeRoot;
        if ( !patchElement.hasAttribute(TYPE) ) {
            throw new XmlException("The patch has no type");
        }
        int type = ParametricCurvePersistence.integerAttribute(patchElement,
                                                               TYPE);
        ArrayList<Element> curves = ParametricCurvePersistence.childElements(
            patchElement, ParametricCurvePersistence.rootName);
        if ( curves.isEmpty() ) {
            throw new XmlException("The patch has no contour curve");
        }
        ParametricCurve contour =
            ParametricCurvePersistence.nodeToParametricCurve(curves.get(0));

        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        int approximationSteps = patch.getApproximationSteps();
        if ( patchElement.hasAttribute(APPROXIMATION_STEPS) ) {
            approximationSteps = ParametricCurvePersistence.integerAttribute(
                patchElement, APPROXIMATION_STEPS);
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
    private static void checkFergusonContour(ParametricCurve contour)
        throws XmlException
    {
        if ( contour.getPointSize() < 4 ) {
            throw new XmlException(
                "The contour of a Ferguson patch has less than 4 points");
        }
        for ( int i = 0; i < 4; i++ ) {
            if ( contour.getPoint(i) == null ||
                 contour.getPoint(i).length < 3 ) {
                throw new XmlException("The point " + i + " of the contour" +
                    " of a Ferguson patch has not 3 vectors");
            }
        }
    }

    /**
    @param patch patch to write
    @param document document that creates the nodes
    @return a new `ParametricBiCubicPatch` element, not yet in the document
    @throws XmlException if the patch has no contour curve
    */
    public static Element toElement(ParametricBiCubicPatch patch,
                                    Document document) throws XmlException {
        if ( patch.getContourCurve() == null ) {
            throw new XmlException("The patch has no contour curve");
        }
        Element patchElement = document.createElement(rootName);
        patchElement.setAttribute(APPROXIMATION_STEPS,
                                  "" + patch.getApproximationSteps());
        patchElement.setAttribute(TYPE, "" + patch.getType());
        patchElement.appendChild(ParametricCurvePersistence.toElement(
            patch.getContourCurve(), document));
        return patchElement;
    }
}
