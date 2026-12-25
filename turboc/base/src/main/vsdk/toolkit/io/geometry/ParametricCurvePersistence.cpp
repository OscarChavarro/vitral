#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Integer.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "java/util/StringTokenizer.h"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"
#include "org/w3c/dom/NodeList.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/io/XmlException.h"
#include "vsdk/toolkit/io/geometry/ParametricCurvePersistence.h"

const char* const ParametricCurvePersistence::rootName = "ParametricCurve";

/// BORROW: string constant; never deleted.
static const char* const POINT = "Point";
/// BORROW: string constant; never deleted.
static const char* const VECTOR = "Vector3Dd";
/// BORROW: string constant; never deleted.
static const char* const APPROXIMATION_STEPS = "approximationSteps";
/// BORROW: string constant; never deleted.
static const char* const TYPE = "type";

/**
The vector of a `Vector3Dd` element: three numbers separated by white space.
@throws XmlException if it has not three numbers
*/
/// BORROW: `elementRef`: valid during the call; never deleted here.
static Vector3Dd toVector(const Element* elementRef)
{
    String text = elementRef->getTextContent().trim();
    StringTokenizer tokens(text);
    ArrayList<String> coordinates;
    while ( tokens.hasMoreTokens() ) {
        coordinates.add(tokens.nextToken());
    }
    if ( coordinates.size() != 3 ) {
        String message("The vector \"");
        message += text;
        message += "\" has not three coordinates";
        throw XmlException(message);
    }
    double x = 0;
    double y = 0;
    double z = 0;
    try {
        x = Double::parseDouble(coordinates.get(0));
        y = Double::parseDouble(coordinates.get(1));
        z = Double::parseDouble(coordinates.get(2));
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const NumberFormatException& ) {
        String message("The vector \"");
        message += text;
        message += "\" is malformed";
        throw XmlException(message);
    }
#endif
    return Vector3Dd(x, y, z);
}

/** Java's `"" + v`. */
static String text(double value)
{
    return Double::toString(value);
}

BOOLEAN ParametricCurvePersistence::isElement(const Node* nodeRef,
                                              const String& name)
{
    return nodeRef != NULL && nodeRef->getNodeType() == Node::ELEMENT_NODE &&
        nodeRef->getNodeName().equals(name);
}

ArrayList<Element*> ParametricCurvePersistence::childElements(
    const Element* parentRef, const String& name)
{
    ArrayList<Element*> children;
    NodeList nodes = parentRef->getChildNodes();
    int i;
    for ( i = 0; i < nodes.getLength(); i++ ) {
        if ( isElement(nodes.item(i), name) ) {
            children.add((Element*)nodes.item(i));
        }
    }
    return children;
}

int ParametricCurvePersistence::integerAttribute(const Element* elementRef,
                                                 const String& name)
{
    String value = elementRef->getAttribute(name).trim();
    int result = 0;
    try {
        result = Integer::parseInt(value);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const NumberFormatException& ) {
        String message("The attribute ");
        message += name;
        message += " \"";
        message += value;
        message += "\" is not an integer";
        throw XmlException(message);
    }
#endif
    return result;
}

/** Adds to the curve the points of the `Point` children of the element. */
/// BORROW: `curveRef`, `curveElementRef`: valid during the call; never deleted here.
static void readPoints(ParametricCurve* curveRef, const Element* curveElementRef)
{
    ArrayList<Element*> points =
        ParametricCurvePersistence::childElements(curveElementRef, POINT);
    long int i;
    long int j;
    for ( i = 0; i < points.size(); i++ ) {
        /// BORROW: element of `points`; valid in this function; never deleted here.
        Element* pointRef = points.get(i);
        if ( !pointRef->hasAttribute(TYPE) ) {
            throw XmlException("A point has no type");
        }
        int type = ParametricCurvePersistence::integerAttribute(pointRef, TYPE);
        ArrayList<Element*> vectorElements =
            ParametricCurvePersistence::childElements(pointRef, VECTOR);
        // An empty list stands for Java's null vectors
        ArrayList<Vector3Dd> vectors;
        for ( j = 0; j < vectorElements.size(); j++ ) {
            vectors.add(toVector(vectorElements.get(j)));
        }
        curveRef->addPoint(vectors, type);
    }
}

ParametricCurve* ParametricCurvePersistence::nodeToParametricCurve(
    const Node* nodeRootRef)
{
    if ( !isElement(nodeRootRef, rootName) ) {
        throw XmlException("The node is not a curve");
    }
    /// BORROW: parameter `nodeRootRef`; valid in this function; never deleted here.
    const Element* curveElementRef = (const Element*)nodeRootRef;
    /// OWN: deleted in this function, returned to the caller.
    ParametricCurve* curve = new ParametricCurve();
    try {
        if ( curveElementRef->hasAttribute(APPROXIMATION_STEPS) ) {
            curve->setApproximationSteps(
                integerAttribute(curveElementRef, APPROXIMATION_STEPS));
        }
        readPoints(curve, curveElementRef);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const XmlException& ) {
        delete curve;
        throw;
    }
#endif
    return curve;
}

Element* ParametricCurvePersistence::toElement(ParametricCurve* curveRef,
                                               Document* documentRef)
{
    /// OWN: returned to the caller.
    Element* curveElement = documentRef->createElement(rootName);
    curveElement->setAttribute(APPROXIMATION_STEPS,
        String::valueOf(curveRef->getApproximationSteps()));
    int i;
    long int j;
    for ( i = 0; i < curveRef->getPointSize(); i++ ) {
        /// OWN: handed to list `children`, returned to the caller.
        Element* point = documentRef->createElement(POINT);
        point->setAttribute(TYPE, String::valueOf(curveRef->getPointType(i)));
        const ArrayList<Vector3Dd>& vectors = curveRef->getPointVector(i);
        for ( j = 0; j < vectors.size(); j++ ) {
            /// OWN: handed to list `children`, returned to the caller.
            Element* vector = documentRef->createElement(VECTOR);
            const Vector3Dd& v = vectors.get(j);
            String coordinates = text(v.x());
            coordinates += " ";
            coordinates += text(v.y());
            coordinates += " ";
            coordinates += text(v.z());
            vector->setTextContent(coordinates);
            point->appendChild(vector);
        }
        curveElement->appendChild(point);
    }
    return curveElement;
}
