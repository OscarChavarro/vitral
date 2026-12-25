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
    /// BORROW: string constant; never deleted.
    static const char* const rootName;

    /**
    @param nodeRootRef a `ParametricCurve` element
    @return a new curve with the points of the element, owned by the caller
    @throws XmlException if the node is not a curve, or an attribute or a
    vector is malformed
    */
    /// BORROW: `nodeRootRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static ParametricCurve* nodeToParametricCurve(
        const Node* nodeRootRef);

    /**
    @param curveRef curve to write
    @param documentRef document that creates the nodes
    @return a new `ParametricCurve` element, not yet in the document
    */
    /// BORROW: `curveRef`, `documentRef`: valid during the call; never deleted here.
    /// OWN (return): new element without parent; the caller deletes it or appends it to a node.
    static Element* toElement(ParametricCurve* curveRef,
                                            Document* documentRef);

    /** True when the node is an element with the name. */
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    static BOOLEAN isElement(const Node* nodeRef,
                          const String& name);

    /** The child elements of the element with the name, in order. */
    /// BORROW: `parentRef`: valid during the call; never deleted here.
    static ArrayList<Element*> childElements(
        const Element* parentRef, const String& name);

    /**
    The value of an attribute of the element as an integer.
    @throws XmlException if it is not an integer
    */
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    static int integerAttribute(const Element* elementRef,
                                const String& name);
};

#endif
