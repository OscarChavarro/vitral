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

namespace {
/// BORROW: string constant; never deleted.
const char* const TYPE = "type";
/// BORROW: string constant; never deleted.
const char* const APPROXIMATION_STEPS = "approximationSteps";

/**
A Ferguson patch takes the position and the two tangents of the first four
points of its contour.
@throws XmlException if the contour has not them
*/
/// BORROW: `contourRef`: valid during the call; never deleted here.
void checkFergusonContour(ParametricCurve* contourRef)
{
    if ( contourRef->getPointSize() < 4 ) {
        throw XmlException(
            "The contour of a Ferguson patch has less than 4 points");
    }
    for ( int i = 0; i < 4; i++ ) {
        if ( contourRef->getPointVector(i).size() < 3 ) {
            throw XmlException(java::String("The point ") +
                java::String::valueOf(i) + " of the contour" +
                " of a Ferguson patch has not 3 vectors");
        }
    }
}
}

ParametricBiCubicPatch*
ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(
    const org::w3c::dom::Node* nodeRootRef)
{
    if ( !ParametricCurvePersistence::isElement(nodeRootRef, rootName) ) {
        throw XmlException("The node is not a patch");
    }
    /// BORROW: parameter `nodeRootRef`; valid in this function; never deleted here.
    const org::w3c::dom::Element* patchElementRef =
        static_cast<const org::w3c::dom::Element*>(nodeRootRef);
    if ( !patchElementRef->hasAttribute(TYPE) ) {
        throw XmlException("The patch has no type");
    }
    int type = ParametricCurvePersistence::integerAttribute(patchElementRef,
                                                            TYPE);
    java::ArrayList<org::w3c::dom::Element*> curves =
        ParametricCurvePersistence::childElements(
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
        int approximationSteps = patch->getApproximationSteps();
        if ( patchElementRef->hasAttribute(APPROXIMATION_STEPS) ) {
            approximationSteps = ParametricCurvePersistence::integerAttribute(
                patchElementRef, APPROXIMATION_STEPS);
        }
        if ( type == ParametricBiCubicPatch::FERGUSON ) {
            checkFergusonContour(contour);
            patch->buildFergusonPatch(contour);
        }
        else {
            patch->setType(type);
        }
        patch->setApproximationSteps(approximationSteps);
    }
    catch ( ... ) {
        delete patch;
        throw;
    }
    return patch;
}

org::w3c::dom::Element* ParametricBiCubicPatchPersistence::toElement(
    ParametricBiCubicPatch* patchRef, org::w3c::dom::Document* documentRef)
{
    if ( patchRef->getContourCurve() == nullptr ) {
        throw XmlException("The patch has no contour curve");
    }
    /// OWN: returned to the caller.
    org::w3c::dom::Element* patchElement = documentRef->createElement(rootName);
    patchElement->setAttribute(APPROXIMATION_STEPS,
        java::String::valueOf(patchRef->getApproximationSteps()));
    patchElement->setAttribute(TYPE, java::String::valueOf(patchRef->getType()));
    patchElement->appendChild(ParametricCurvePersistence::toElement(
        patchRef->getContourCurve(), documentRef));
    return patchElement;
}
