#ifndef __CSG_POINT_ATTRIBUTION__
#define __CSG_POINT_ATTRIBUTION__
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
#include "vsdk/toolkit/environment/scene/csg/CsgVersionStamp.h"
class CsgOperandView;
// Complete set of certified boundary owners. Paths borrow scene identities;
// the version stamp tells whether they are still current.
class CsgPointAttribution {
private:
    java::ArrayList<CsgPointWitness> owners;
    bool complete;
    CsgVersionStamp versions;
public:
    CsgPointAttribution();
    CsgPointAttribution(const CsgPointAttribution& other);
    CsgPointAttribution& operator=(const CsgPointAttribution& other);
    ~CsgPointAttribution();
    void clear();
    void begin();
    bool add(const CsgPointWitness& owner);
    bool append(const CsgPointAttribution& other);
    /// BORROW: `operandRef`: operand of the classified CSG expression, kept in the paths of
    /// `owners`; the expression must outlive them.
    bool prepend(const CsgOperandView* operandRef);
    void reverseOrientation();
    bool isComplete() const;
    long int getCount() const;
    /// BORROW (return): address of `get`; never deleted by the caller.
    const CsgPointWitness* getOwner(long int index) const;
    CsgVersionStamp& getVersions();
    const CsgVersionStamp& getVersions() const;
};
#endif
