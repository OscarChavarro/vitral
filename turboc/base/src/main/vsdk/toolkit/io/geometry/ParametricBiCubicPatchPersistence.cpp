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

/// BORROW: string constant; never deleted.
static const char* const TYPE = "type";
/// BORROW: string constant; never deleted.
static const char* const APPROXIMATION_STEPS = "approximationSteps";

/**
A Ferguson patch takes the position and the two tangents of the first four
points of its contour.
@throws XmlException if the contour has not them
*/
/// BORROW: `contourRef`: valid during the call; never deleted here.
static void checkFergusonContour(ParametricCurve* contourRef)
{
    if ( contourRef->getPointSize() < 4 ) {
        throw XmlException(
            "The contour of a Ferguson patch has less than 4 points");
    }
    int i;
    for ( i = 0; i < 4; i++ ) {
        if ( contourRef->getPointVector(i).size() < 3 ) {
            String message("The point ");
            message += String::valueOf(i);
            message += " of the contour of a Ferguson patch has not 3 vectors";
            throw XmlException(message);
        }
    }
}

/**
Sets in the patch, which has its contour, its type and the approximation
steps of the element.
*/
/// BORROW: `patchRef`, `patchElementRef`: valid during the call; never deleted here.
static void setUpPatch(ParametricBiCubicPatch* patchRef, int type,
                       const Element* patchElementRef)
{
    int approximationSteps = patchRef->getApproximationSteps();
    if ( patchElementRef->hasAttribute(APPROXIMATION_STEPS) ) {
        approximationSteps = ParametricCurvePersistence::integerAttribute(
            patchElementRef, APPROXIMATION_STEPS);
    }
    if ( type == ParametricBiCubicPatch::FERGUSON ) {
        checkFergusonContour(patchRef->getContourCurve());
        patchRef->buildFergusonPatch(patchRef->getContourCurve());
    }
    else {
        patchRef->setType(type);
    }
    patchRef->setApproximationSteps(approximationSteps);
}

ParametricBiCubicPatch*
ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(
    const Node* nodeRootRef)
{
    if ( !ParametricCurvePersistence::isElement(nodeRootRef, rootName) ) {
        throw XmlException("The node is not a patch");
    }
    /// BORROW: parameter `nodeRootRef`; valid in this function; never deleted here.
    const Element* patchElementRef = (const Element*)nodeRootRef;
    if ( !patchElementRef->hasAttribute(TYPE) ) {
        throw XmlException("The patch has no type");
    }
    int type = ParametricCurvePersistence::integerAttribute(patchElementRef,
                                                            TYPE);
    ArrayList<Element*> curves = ParametricCurvePersistence::childElements(
        patchElementRef, ParametricCurvePersistence::rootName);
    if ( curves.size() == 0 ) {
        throw XmlException("The patch has no contour curve");
    }
    /// OWN: handed to `patch`, which deletes it from then on.
    ParametricCurve* contour =
        ParametricCurvePersistence::nodeToParametricCurve(curves.get(0));

    /// OWN: deleted in this function, returned to the caller.
    ParametricBiCubicPatch* patch = new ParametricBiCubicPatch();
    patch->setContourCurve(contour);
    try {
        setUpPatch(patch, type, patchElementRef);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        delete patch;
        throw;
    }
#endif
    return patch;
}

Element* ParametricBiCubicPatchPersistence::toElement(
    ParametricBiCubicPatch* patchRef, Document* documentRef)
{
    if ( patchRef->getContourCurve() == NULL ) {
        throw XmlException("The patch has no contour curve");
    }
    /// OWN: returned to the caller.
    Element* patchElement = documentRef->createElement(rootName);
    patchElement->setAttribute(APPROXIMATION_STEPS,
        String::valueOf(patchRef->getApproximationSteps()));
    patchElement->setAttribute(TYPE, String::valueOf(patchRef->getType()));
    patchElement->appendChild(ParametricCurvePersistence::toElement(
        patchRef->getContourCurve(), documentRef));
    return patchElement;
}
