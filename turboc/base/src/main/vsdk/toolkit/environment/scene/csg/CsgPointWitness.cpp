#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
CsgPointWitness::CsgPointWitness() : path(4), reversed(FALSE) {}
CsgPointWitness::CsgPointWitness(const CsgPointWitness& other) : path(other.path), reversed(other.reversed) {}
CsgPointWitness& CsgPointWitness::operator=(const CsgPointWitness& other)
{
    // Reuses the existing storage, see RayInstancePath.
    if (this!=&other) {
        path.clear();
        for (long int i=0;i<other.path.size();++i) path.add(other.path.get(i));
        reversed=other.reversed;
    }
    return *this;
}
CsgPointWitness::~CsgPointWitness() {}
void CsgPointWitness::clear() { path.clear(); reversed=FALSE; }
BOOLEAN CsgPointWitness::prepend(const CsgOperandView* operandRef)
{
    if (!operandRef || !path.add(operandRef)) return FALSE;
    for (long int i=path.size()-1;i>0;--i) path.get(i)=path.get(i-1);
    path.get(0)=operandRef;
    return TRUE;
}
void CsgPointWitness::reverseOrientation() { reversed=!reversed; }
BOOLEAN CsgPointWitness::isAvailable() const { return path.size()>0; }
BOOLEAN CsgPointWitness::isReversed() const { return reversed; }
long int CsgPointWitness::getLength() const { return path.size(); }
const CsgOperandView* CsgPointWitness::getOperand(long int index) const
{ return index>=0 && index<path.size() ? path.get(index) : (const CsgOperandView*)NULL; }
