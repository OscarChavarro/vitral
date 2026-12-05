#ifndef __PRMTRC_CRV_PRSSTNC__
#define __PRMTRC_CRV_PRSSTNC__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class Document;
class Element;
class Node;

class ParametricCurve;

/**
XML persistence of a `ParametricCurve`:

    <ParametricCurve approximationSteps="12">
      <Point type="4">
        <Vector3Dd>0.0 0.0 0.0</Vector3Dd> ...
      </Point> ...
    </ParametricCurve>

Each `Point` has the type of the point and its vectors, as many as the point
has (none for a `BREAK`). Nodes that are not elements, like the white space
of an indented file, are skipped. The element names are compared with
`getNodeName`, so the nodes may come from any document, namespace aware or
not.
*/
class ParametricCurvePersistence {
public:
    static const char* const rootName;

    /**
    @param nodeRoot a `ParametricCurve` element
    @return a new curve with the points of the element, owned by the caller
    @throws XmlException if the node is not a curve, or an attribute or a
    vector is malformed
    */
    static ParametricCurve* nodeToParametricCurve(
        const Node* nodeRoot);

    /**
    @param curve curve to write
    @param document document that creates the nodes
    @return a new `ParametricCurve` element, not yet in the document
    */
    static Element* toElement(ParametricCurve* curve,
                                            Document* document);

    /** True when the node is an element with the name. */
    static BOOLEAN isElement(const Node* node,
                          const String& name);

    /** The child elements of the element with the name, in order. */
    static ArrayList<Element*> childElements(
        const Element* parent, const String& name);

    /**
    The value of an attribute of the element as an integer.
    @throws XmlException if it is not an integer
    */
    static int integerAttribute(const Element* element,
                                const String& name);
};

#endif
