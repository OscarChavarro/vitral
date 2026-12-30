package vsdk.toolkit.io.geometry;

import java.util.ArrayList;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.XmlException;

/**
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
names are compared with `getNodeName`, so the nodes may come from any
document, namespace aware or not.
*/
public class ParametricCurvePersistence extends FilePersistenceElement {
    public static final String rootName = "ParametricCurve";
    private static final String POINT = "Point";
    private static final String VECTOR = "Vector3Dd";
    private static final String APPROXIMATION_STEPS = "approximationSteps";
    private static final String TYPE = "type";

    /**
    @param nodeRootRef a `ParametricCurve` element
    @return a new curve with the points of the element
    @throws XmlException if the node is not a curve, or an attribute or a
    vector is malformed
    */
    /// BORROW: `nodeRootRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static ParametricCurve nodeToParametricCurve(Node nodeRootRef) throws
        XmlException {
        if ( !isElement(nodeRootRef, rootName) ) {
            throw new XmlException("The node is not a curve");
        }
        /// BORROW: parameter `nodeRootRef`; valid in this method.
        Element curveElementRef = (Element)nodeRootRef;
        /// OWN: used only in this method, returned to the caller.
        ParametricCurve curve = new ParametricCurve();
        if ( curveElementRef.hasAttribute(APPROXIMATION_STEPS) ) {
            curve.setApproximationSteps(
                integerAttribute(curveElementRef, APPROXIMATION_STEPS));
        }

        /// BORROW: element of `points`; valid in this method.
        for ( Element pointRef : childElements(curveElementRef, POINT) ) {
            if ( !pointRef.hasAttribute(TYPE) ) {
                throw new XmlException("A point has no type");
            }
            int type = integerAttribute(pointRef, TYPE);
            ArrayList<Element> vectorElements = childElements(pointRef, VECTOR);
            Vector3Dd[] vectors = null;
            if ( !vectorElements.isEmpty() ) {
                vectors = new Vector3Dd[vectorElements.size()];
                for ( int i = 0; i < vectors.length; i++ ) {
                    vectors[i] = toVector(vectorElements.get(i));
                }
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
    /// BORROW: `curveRef`, `documentRef`: valid during the call.
    /// OWN (return): new element without parent; the caller holds it or appends it to a node.
    public static Element toElement(ParametricCurve curveRef,
                                    Document documentRef) throws XmlException {
        /// OWN: returned to the caller.
        Element curveElement = documentRef.createElement(rootName);
        curveElement.setAttribute(APPROXIMATION_STEPS,
                                  "" + curveRef.getApproximationSteps());
        for ( int i = 0; i < curveRef.getPointSize(); i++ ) {
            /// OWN: handed to list `children`, returned to the caller.
            Element point = documentRef.createElement(POINT);
            point.setAttribute(TYPE, "" + curveRef.getTypes().get(i));
            Vector3Dd[] vectors = curveRef.getPoint(i);
            for ( int j = 0; vectors != null && j < vectors.length; j++ ) {
                /// OWN: handed to list `children`, returned to the caller.
                Element vector = documentRef.createElement(VECTOR);
                Vector3Dd v = vectors[j];
                vector.setTextContent(v.x() + " " + v.y() + " " + v.z());
                point.appendChild(vector);
            }
            curveElement.appendChild(point);
        }
        return curveElement;
    }

    /** True when the node is an element with the name. */
    /// BORROW: `nodeRef`: valid during the call.
    static boolean isElement(Node nodeRef, String name)
    {
        return nodeRef != null && nodeRef.getNodeType() == Node.ELEMENT_NODE &&
            nodeRef.getNodeName().equals(name);
    }

    /** The child elements of the element with the name, in order. */
    /// BORROW: `parentRef`: valid during the call.
    static ArrayList<Element> childElements(Element parentRef, String name)
    {
        ArrayList<Element> children = new ArrayList<Element>();
        NodeList nodes = parentRef.getChildNodes();
        for ( int i = 0; i < nodes.getLength(); i++ ) {
            if ( isElement(nodes.item(i), name) ) {
                children.add((Element)nodes.item(i));
            }
        }
        return children;
    }

    /**
    The value of an attribute of the element as an integer.
    @throws XmlException if it is not an integer
    */
    /// BORROW: `elementRef`: valid during the call.
    static int integerAttribute(Element elementRef, String name)
        throws XmlException
    {
        String value = elementRef.getAttribute(name).trim();
        try {
            return Integer.parseInt(value);
        }
        catch ( NumberFormatException e ) {
            throw new XmlException("The attribute " + name + " \"" + value +
                                   "\" is not an integer", e);
        }
    }

    /**
    The vector of a `Vector3Dd` element: three numbers separated by white
    space.
    @throws XmlException if it has not three numbers
    */
    /// BORROW: `elementRef`: valid during the call.
    private static Vector3Dd toVector(Element elementRef) throws XmlException
    {
        String text = elementRef.getTextContent().trim();
        String[] coordinates = text.split("\\s+");
        if ( coordinates.length != 3 ) {
            throw new XmlException("The vector \"" + text +
                                   "\" has not three coordinates");
        }
        try {
            return new Vector3Dd(Double.parseDouble(coordinates[0]),
                                 Double.parseDouble(coordinates[1]),
                                 Double.parseDouble(coordinates[2]));
        }
        catch ( NumberFormatException e ) {
            throw new XmlException("The vector \"" + text +
                                   "\" is malformed", e);
        }
    }
}
