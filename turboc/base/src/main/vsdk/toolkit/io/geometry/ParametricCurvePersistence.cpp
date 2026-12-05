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

static const char* const POINT = "Point";
static const char* const VECTOR = "Vector3Dd";
static const char* const APPROXIMATION_STEPS = "approximationSteps";
static const char* const TYPE = "type";

/**
The vector of a `Vector3Dd` element: three numbers separated by white space.
@throws XmlException if it has not three numbers
*/
static Vector3Dd toVector(const Element* element)
{
    String text = element->getTextContent().trim();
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

BOOLEAN ParametricCurvePersistence::isElement(const Node* node,
                                              const String& name)
{
    return node != NULL && node->getNodeType() == Node::ELEMENT_NODE &&
        node->getNodeName().equals(name);
}

ArrayList<Element*> ParametricCurvePersistence::childElements(
    const Element* parent, const String& name)
{
    ArrayList<Element*> children;
    NodeList nodes = parent->getChildNodes();
    int i;
    for ( i = 0; i < nodes.getLength(); i++ ) {
        if ( isElement(nodes.item(i), name) ) {
            children.add((Element*)nodes.item(i));
        }
    }
    return children;
}

int ParametricCurvePersistence::integerAttribute(const Element* element,
                                                 const String& name)
{
    String value = element->getAttribute(name).trim();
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
static void readPoints(ParametricCurve* curve, const Element* curveElement)
{
    ArrayList<Element*> points =
        ParametricCurvePersistence::childElements(curveElement, POINT);
    long int i;
    long int j;
    for ( i = 0; i < points.size(); i++ ) {
        Element* point = points.get(i);
        if ( !point->hasAttribute(TYPE) ) {
            throw XmlException("A point has no type");
        }
        int type = ParametricCurvePersistence::integerAttribute(point, TYPE);
        ArrayList<Element*> vectorElements =
            ParametricCurvePersistence::childElements(point, VECTOR);
        // An empty list stands for Java's null vectors
        ArrayList<Vector3Dd> vectors;
        for ( j = 0; j < vectorElements.size(); j++ ) {
            vectors.add(toVector(vectorElements.get(j)));
        }
        curve->addPoint(vectors, type);
    }
}

ParametricCurve* ParametricCurvePersistence::nodeToParametricCurve(
    const Node* nodeRoot)
{
    if ( !isElement(nodeRoot, rootName) ) {
        throw XmlException("The node is not a curve");
    }
    const Element* curveElement = (const Element*)nodeRoot;
    ParametricCurve* curve = new ParametricCurve();
    try {
        if ( curveElement->hasAttribute(APPROXIMATION_STEPS) ) {
            curve->setApproximationSteps(
                integerAttribute(curveElement, APPROXIMATION_STEPS));
        }
        readPoints(curve, curveElement);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const XmlException& ) {
        delete curve;
        throw;
    }
#endif
    return curve;
}

Element* ParametricCurvePersistence::toElement(ParametricCurve* curve,
                                               Document* document)
{
    Element* curveElement = document->createElement(rootName);
    curveElement->setAttribute(APPROXIMATION_STEPS,
        String::valueOf(curve->getApproximationSteps()));
    int i;
    long int j;
    for ( i = 0; i < curve->getPointSize(); i++ ) {
        Element* point = document->createElement(POINT);
        point->setAttribute(TYPE, String::valueOf(curve->getPointType(i)));
        const ArrayList<Vector3Dd>& vectors = curve->getPointVector(i);
        for ( j = 0; j < vectors.size(); j++ ) {
            Element* vector = document->createElement(VECTOR);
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
