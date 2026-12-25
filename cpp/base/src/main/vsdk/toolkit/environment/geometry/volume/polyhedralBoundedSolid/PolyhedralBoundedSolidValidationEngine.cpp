#include "java/util/Collections.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricCollapsedLaminaStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricPlanarityStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictFaceIntersectionsStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictLoopsStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_TopologicalIntegrityStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

java::AtomicLong PolyhedralBoundedSolidValidationEngine::strictValidationInvocationCount(0L);

namespace {

/// BORROW: string constant; never deleted.
const char* const CLASS_NAME = "PolyhedralBoundedSolidValidationEngine";

/**
Runs the strategies in order, stopping at the first failure.
@return true when all strategies succeed
*/
/// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
bool runStrategies(
    java::ArrayList<_PolyhedralBoundedSolidValidationStrategy*>& strategies,
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    java::String* msgRef)
{
    bool ok = true;
    long int i;

    for ( i = 0; i < strategies.size(); i++ ) {
        if ( !strategies.get(i)->validate(solidRef, numericContext, msgRef) ) {
            ok = false;
            break;
        }
    }
    for ( i = 0; i < strategies.size(); i++ ) {
        delete strategies.get(i);
    }
    return ok;
}

/// BORROW: `msgRef`: valid during the call; never deleted here.
void append(java::String* msgRef, const java::String& text)
{
    if ( msgRef != 0 ) {
        *msgRef += text;
    }
}

} // namespace

bool PolyhedralBoundedSolidValidationEngine::validateIntermediate(
    PolyhedralBoundedSolid* solidRef,
    bool acceptingFacesWithoutArea)
{
    java::String msg;
    bool ok;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    java::ArrayList<_PolyhedralBoundedSolidValidationStrategy*> strategies;

    strategies.add(new _GeometricPlanarityStrategy(acceptingFacesWithoutArea));
    strategies.add(new _TopologicalIntegrityStrategy());
    ok = runStrategies(strategies, solidRef, numericContext, &msg);

    solidRef->setValidationState(ok);
    if ( !ok ) {
        Logger::reportMessage(CLASS_NAME, Logger::WARNING,
            "validateIntermediate",
            java::String("Solid validation test failed!:\n") + msg);
    }
    return ok;
}

/**
Validates both operands of a boolean operation before the pipeline
starts: validateIntermediate on each solid, no coincident vertices, and
unique face and vertex ids. Returns true only when both solids pass all
checks; the reasons go to `msgRef`.

It only reads. Until plan-stage11 Phase C it welded the coincident
vertices it found and validated again, so validating could change the
operands. The set operator now prepares its own copies of the operands
before calling this (see
`PolyhedralBoundedSolidTopologyEditing::weldCoincidentVertices`).
*/
bool PolyhedralBoundedSolidValidationEngine::validateBooleanInputs(
    PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef,
    java::String* msgRef)
{
    bool ok = true;

    if ( !validateIntermediate(solidARef, false) ) {
        append(msgRef, "solidA failed validateIntermediate\n");
        ok = false;
    }
    if ( !validateIntermediate(solidBRef, false) ) {
        append(msgRef, "solidB failed validateIntermediate\n");
        ok = false;
    }
    if ( !ok ) {
        return false;
    }
    ok &= validateBooleanInput("solidA", solidARef, msgRef);
    ok &= validateBooleanInput("solidB", solidBRef, msgRef);
    return ok;
}

bool PolyhedralBoundedSolidValidationEngine::validateBooleanInput(
    const java::String& name,
    PolyhedralBoundedSolid* solidRef,
    java::String* msgRef)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    java::String sub;
    bool ok = true;

    if ( !PolyhedralBoundedSolidGeometricValidator
            ::validateNoCoincidentVertices(solidRef, context, &sub) ) {
        append(msgRef, name + " has coincident vertices:\n" + sub);
        ok = false;
    }
    sub = "";
    if ( !PolyhedralBoundedSolidGeometricValidator
            ::validateUniqueFaceAndVertexIds(solidRef, &sub) ) {
        append(msgRef, name + " has ID violations:\n" + sub);
        ok = false;
    }
    return ok;
}

bool PolyhedralBoundedSolidValidationEngine::validateStrict(PolyhedralBoundedSolid* solidRef)
{
    java::String msg;
    return validateStrict(solidRef, &msg);
}

bool PolyhedralBoundedSolidValidationEngine::validateStrict(
    PolyhedralBoundedSolid* solidRef,
    java::String* msgRef)
{
    java::String localMsg;
    bool ok;

    if ( msgRef == 0 ) {
        msgRef = &localMsg;
    }
    strictValidationInvocationCount.incrementAndGet();

    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    java::ArrayList<_PolyhedralBoundedSolidValidationStrategy*> strategies;

    strategies.add(new _GeometricPlanarityStrategy(false));
    strategies.add(new _TopologicalIntegrityStrategy());
    strategies.add(new _GeometricStrictLoopsStrategy());
    strategies.add(new _GeometricCollapsedLaminaStrategy());
    strategies.add(new _GeometricStrictFaceIntersectionsStrategy());
    ok = runStrategies(strategies, solidRef, numericContext, msgRef);

    if ( ok ) {
        PolyhedralBoundedSolidTopologySummary topology =
            PolyhedralBoundedSolidTopologySummary::from(solidRef);
        if ( topology.hasUniversalContradiction() ) {
            *msgRef += java::String("  - Global topology contradiction: ") +
                topology.toString() + "\n";
            ok = false;
        }
    }

    solidRef->setValidationState(ok);
    if ( !ok ) {
        Logger::reportMessage(CLASS_NAME, Logger::WARNING, "validateStrict",
            java::String("Solid validation test failed!:\n") + *msgRef);
    }
    return ok;
}

long PolyhedralBoundedSolidValidationEngine::getStrictValidationInvocationCount()
{
    return (long)strictValidationInvocationCount.get();
}

void PolyhedralBoundedSolidValidationEngine::resetStrictValidationInvocationCount()
{
    strictValidationInvocationCount.set(0L);
}

bool PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(
    PolyhedralBoundedSolid* aRef,
    PolyhedralBoundedSolid* bRef,
    double tolerance)
{
    if ( aRef == 0 || bRef == 0 ) {
        return false;
    }
    if ( aRef->getVerticesList().size() != bRef->getVerticesList().size() ) {
        return false;
    }
    if ( aRef->getEdgesList().size() != bRef->getEdgesList().size() ) {
        return false;
    }
    if ( aRef->getPolygonsList().size() != bRef->getPolygonsList().size() ) {
        return false;
    }
    /// OWN: deleted in this function.
    double* ma = aRef->getMinMax();
    /// OWN: deleted in this function.
    double* mb = bRef->getMinMax();
    bool sameBox = true;
    for ( int i = 0; i < 6; i++ ) {
        if ( std::fabs(ma[i] - mb[i]) > tolerance ) {
            sameBox = false;
            break;
        }
    }
    delete[] ma;
    delete[] mb;
    if ( !sameBox ) {
        return false;
    }

    // Pairwise vertex coincidence: every vertex in A has at least
    // one matching counterpart in B (and by cardinality this implies
    // a bijection). O(n^2) on vertex count.
    long int n = aRef->getVerticesList().size();
    java::ArrayList<bool> matched = java::Collections::nCopies<bool>((size_t)n, false);
    for ( long int i = 0; i < n; i++ ) {
        Vector3Dd pa = aRef->getVerticesList().get(i)->getPosition();
        bool found = false;
        for ( long int j = 0; j < n; j++ ) {
            if ( matched.get(j) ) continue;
            Vector3Dd pb = bRef->getVerticesList().get(j)->getPosition();
            if ( std::fabs(pa.x() - pb.x()) <= tolerance
                 && std::fabs(pa.y() - pb.y()) <= tolerance
                 && std::fabs(pa.z() - pb.z()) <= tolerance ) {
                matched.get(j) = true;
                found = true;
                break;
            }
        }
        if ( !found ) return false;
    }
    return true;
}
