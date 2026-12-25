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

namespace {
/// BORROW: string constant; never deleted.
const char* const POINT = "Point";
/// BORROW: string constant; never deleted.
const char* const VECTOR = "Vector3Dd";
/// BORROW: string constant; never deleted.
const char* const APPROXIMATION_STEPS = "approximationSteps";
/// BORROW: string constant; never deleted.
const char* const TYPE = "type";

/**
The vector of a `Vector3Dd` element: three numbers separated by white space.
@throws XmlException if it has not three numbers
*/
/// BORROW: `elementRef`: valid during the call; never deleted here.
Vector3Dd toVector(const org::w3c::dom::Element* elementRef)
{
    java::String text = elementRef->getTextContent().trim();
    java::StringTokenizer tokens(text);
    java::ArrayList<java::String> coordinates;
    while ( tokens.hasMoreTokens() ) {
        coordinates.add(tokens.nextToken());
    }
    if ( coordinates.size() != 3 ) {
        throw XmlException(java::String("The vector \"") + text +
                           "\" has not three coordinates");
    }
    try {
        return Vector3Dd(java::Double::parseDouble(coordinates.get(0)),
                         java::Double::parseDouble(coordinates.get(1)),
                         java::Double::parseDouble(coordinates.get(2)));
    }
    catch ( const java::NumberFormatException& ) {
        throw XmlException(java::String("The vector \"") + text +
                           "\" is malformed");
    }
}

/** Java's `"" + v`. */
java::String text(double value)
{
    return java::Double::toString(value);
}
}

bool ParametricCurvePersistence::isElement(const org::w3c::dom::Node* nodeRef,
                                           const java::String& name)
{
    return nodeRef != nullptr &&
        nodeRef->getNodeType() == org::w3c::dom::Node::ELEMENT_NODE &&
        nodeRef->getNodeName().equals(name);
}

java::ArrayList<org::w3c::dom::Element*>
ParametricCurvePersistence::childElements(
    const org::w3c::dom::Element* parentRef, const java::String& name)
{
    java::ArrayList<org::w3c::dom::Element*> children;
    org::w3c::dom::NodeList nodes = parentRef->getChildNodes();
    for ( int i = 0; i < nodes.getLength(); i++ ) {
        if ( isElement(nodes.item(i), name) ) {
            children.add(static_cast<org::w3c::dom::Element*>(nodes.item(i)));
        }
    }
    return children;
}

int ParametricCurvePersistence::integerAttribute(
    const org::w3c::dom::Element* elementRef, const java::String& name)
{
    java::String value = elementRef->getAttribute(name).trim();
    try {
        return java::Integer::parseInt(value);
    }
    catch ( const java::NumberFormatException& ) {
        throw XmlException(java::String("The attribute ") + name + " \"" +
                           value + "\" is not an integer");
    }
}

ParametricCurve* ParametricCurvePersistence::nodeToParametricCurve(
    const org::w3c::dom::Node* nodeRootRef)
{
    if ( !isElement(nodeRootRef, rootName) ) {
        throw XmlException("The node is not a curve");
    }
    /// BORROW: parameter `nodeRootRef`; valid in this function; never deleted here.
    const org::w3c::dom::Element* curveElementRef =
        static_cast<const org::w3c::dom::Element*>(nodeRootRef);
    /// OWN: deleted in this function, returned to the caller.
    ParametricCurve* curve = new ParametricCurve();
    try {
        if ( curveElementRef->hasAttribute(APPROXIMATION_STEPS) ) {
            curve->setApproximationSteps(
                integerAttribute(curveElementRef, APPROXIMATION_STEPS));
        }

        java::ArrayList<org::w3c::dom::Element*> points =
            childElements(curveElementRef, POINT);
        for ( long int i = 0; i < points.size(); i++ ) {
            /// BORROW: element of `points`; valid in this function; never deleted here.
            org::w3c::dom::Element* pointRef = points.get(i);
            if ( !pointRef->hasAttribute(TYPE) ) {
                throw XmlException("A point has no type");
            }
            int type = integerAttribute(pointRef, TYPE);
            java::ArrayList<org::w3c::dom::Element*> vectorElements =
                childElements(pointRef, VECTOR);
            // An empty list stands for Java's null vectors
            java::ArrayList<Vector3Dd> vectors;
            for ( long int j = 0; j < vectorElements.size(); j++ ) {
                vectors.add(toVector(vectorElements.get(j)));
            }
            curve->addPoint(vectors, type);
        }
    }
    catch ( const XmlException& ) {
        delete curve;
        throw;
    }
    return curve;
}

org::w3c::dom::Element* ParametricCurvePersistence::toElement(
    ParametricCurve* curveRef, org::w3c::dom::Document* documentRef)
{
    /// OWN: returned to the caller.
    org::w3c::dom::Element* curveElement = documentRef->createElement(rootName);
    curveElement->setAttribute(APPROXIMATION_STEPS,
        java::String::valueOf(curveRef->getApproximationSteps()));
    for ( int i = 0; i < curveRef->getPointSize(); i++ ) {
        /// OWN: handed to list `children`, returned to the caller.
        org::w3c::dom::Element* point = documentRef->createElement(POINT);
        point->setAttribute(TYPE, java::String::valueOf(curveRef->getPointType(i)));
        const java::ArrayList<Vector3Dd>& vectors = curveRef->getPointVector(i);
        for ( long int j = 0; j < vectors.size(); j++ ) {
            /// OWN: handed to list `children`, returned to the caller.
            org::w3c::dom::Element* vector = documentRef->createElement(VECTOR);
            const Vector3Dd& v = vectors.get(j);
            vector->setTextContent(text(v.x()) + " " + text(v.y()) + " " +
                                   text(v.z()));
            point->appendChild(vector);
        }
        curveElement->appendChild(point);
    }
    return curveElement;
}
