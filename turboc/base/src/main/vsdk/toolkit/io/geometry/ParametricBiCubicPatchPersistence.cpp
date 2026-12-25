#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/io/XmlException.h"
#include "vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistence.h"
#include "vsdk/toolkit/io/geometry/ParametricCurvePersistence.h"

const char* const ParametricBiCubicPatchPersistence::rootName =
    "ParametricBiCubicPatch";

static const char* const TYPE = "type";
static const char* const APPROXIMATION_STEPS = "approximationSteps";

/**
A Ferguson patch takes the position and the two tangents of the first four
points of its contour.
@throws XmlException if the contour has not them
*/
static void checkFergusonContour(ParametricCurve* contour)
{
    if ( contour->getPointSize() < 4 ) {
        throw XmlException(
            "The contour of a Ferguson patch has less than 4 points");
    }
    int i;
    for ( i = 0; i < 4; i++ ) {
        if ( contour->getPointVector(i).size() < 3 ) {
            String message("The point ");
            message += String::valueOf(i);
            message += " of the contour of a Ferguson patch has not 3 vectors";
            throw XmlException(message);
        }
    }
}

/**
Sets in the patch its contour, its type and the approximation steps of the
element.
*/
static void setUpPatch(ParametricBiCubicPatch* patch, ParametricCurve* contour,
                       int type, const Element* patchElement)
{
    int approximationSteps = patch->getApproximationSteps();
    if ( patchElement->hasAttribute(APPROXIMATION_STEPS) ) {
        approximationSteps = ParametricCurvePersistence::integerAttribute(
            patchElement, APPROXIMATION_STEPS);
    }
    if ( type == ParametricBiCubicPatch::FERGUSON ) {
        checkFergusonContour(contour);
        patch->buildFergusonPatch(contour);
    }
    else {
        patch->setContourCurve(contour);
        patch->setType(type);
    }
    patch->setApproximationSteps(approximationSteps);
}

ParametricBiCubicPatch*
ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(
    const Node* nodeRoot)
{
    if ( !ParametricCurvePersistence::isElement(nodeRoot, rootName) ) {
        throw XmlException("The node is not a patch");
    }
    const Element* patchElement = (const Element*)nodeRoot;
    if ( !patchElement->hasAttribute(TYPE) ) {
        throw XmlException("The patch has no type");
    }
    int type = ParametricCurvePersistence::integerAttribute(patchElement,
                                                            TYPE);
    ArrayList<Element*> curves = ParametricCurvePersistence::childElements(
        patchElement, ParametricCurvePersistence::rootName);
    if ( curves.size() == 0 ) {
        throw XmlException("The patch has no contour curve");
    }
    ParametricCurve* contour =
        ParametricCurvePersistence::nodeToParametricCurve(curves.get(0));

    ParametricBiCubicPatch* patch = new ParametricBiCubicPatch();
    try {
        setUpPatch(patch, contour, type, patchElement);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const XmlException& ) {
        delete contour;
        delete patch;
        throw;
    }
#endif
    return patch;
}

Element* ParametricBiCubicPatchPersistence::toElement(
    ParametricBiCubicPatch* patch, Document* document)
{
    if ( patch->getContourCurve() == NULL ) {
        throw XmlException("The patch has no contour curve");
    }
    Element* patchElement = document->createElement(rootName);
    patchElement->setAttribute(APPROXIMATION_STEPS,
        String::valueOf(patch->getApproximationSteps()));
    patchElement->setAttribute(TYPE, String::valueOf(patch->getType()));
    patchElement->appendChild(ParametricCurvePersistence::toElement(
        patch->getContourCurve(), document));
    return patchElement;
}
