#ifndef __CSG_POINT_CANDIDATE__
#define __CSG_POINT_CANDIDATE__
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointProof.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.h"
// Working value for one operand at a single point and tolerance.
class CsgPointCandidate {
private:
    GeometryContainment::Value result;
    CsgPointWitness witness;
    CsgPointProof proof;
    CsgPointAttribution attribution;

public:
    CsgPointCandidate();
    CsgPointCandidate(const CsgPointCandidate& other);
    CsgPointCandidate& operator=(const CsgPointCandidate& other);
    ~CsgPointCandidate();

    GeometryContainment::Value getResult() const { return result; }
    void setResult(GeometryContainment::Value value) { result = value; }
    const CsgPointWitness &getWitness() const { return witness; }
    void setWitness(const CsgPointWitness &value) { witness = value; }
    const CsgPointProof &getProof() const { return proof; }
    CsgPointProof &getProof() { return proof; }
    void setProof(const CsgPointProof &value) { proof = value; }
    const CsgPointAttribution &getAttribution() const { return attribution; }
    CsgPointAttribution &getAttribution() { return attribution; }
    void setAttribution(const CsgPointAttribution &value) { attribution = value; }
};
#endif
