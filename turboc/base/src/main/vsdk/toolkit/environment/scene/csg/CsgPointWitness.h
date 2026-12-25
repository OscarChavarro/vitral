#ifndef __CSG_POINT_WITNESS__
#define __CSG_POINT_WITNESS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
class CsgOperandView;
// Borrowed root-to-leaf path for a single operand proving a point result.
// Reversal records difference orientation, not a certified boundary hit.
class CsgPointWitness {
private:
    /// BORROW: operands of the classified CSG expression, which must outlive this witness; never
    /// deleted here.
    ArrayList<const CsgOperandView*> path;
    BOOLEAN reversed;
public:
    CsgPointWitness();
    CsgPointWitness(const CsgPointWitness& other);
    CsgPointWitness& operator=(const CsgPointWitness& other);
    ~CsgPointWitness();
    void clear();
    /// BORROW: `operandRef`: operand of the classified CSG expression, kept in `path`; the
    /// expression must outlive this witness.
    BOOLEAN prepend(const CsgOperandView* operandRef);
    void reverseOrientation();
    BOOLEAN isAvailable() const;
    BOOLEAN isReversed() const;
    long int getLength() const;
    /// BORROW (return): element of `path`; never deleted by the caller.
    const CsgOperandView* getOperand(long int index) const;
};
#endif
