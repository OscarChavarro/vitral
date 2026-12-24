#ifndef __CSG_MEMBERSHIP_CODE__
#define __CSG_MEMBERSHIP_CODE__
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgMembershipRule.h"
class CsgExpression;
// The boolean expression of a CSG solid as flat postfix code over the states
// of its leaves, in the leaf order of CsgRayLeafQuery: for the evaluators that
// ask it many times along one ray, without visiting the tree. A code that is
// not negative pushes the state of that leaf; a negative one combines the two
// values on the top of the stack, whose values are bits of one word.
class CsgMembershipCode {
private:
    // One bit of an `unsigned long long` per value, that has 32 on Turbo C++
#ifdef VSDK_HAS_LONG_LONG
    enum { MAXIMUM_DEPTH = 64 };
#else
    enum { MAXIMUM_DEPTH = 32 };
#endif
    enum { UNION_CODE = -1, INTERSECTION_CODE = -2, DIFFERENCE_CODE = -3 };
    ArrayList<int> codes;
    int leafCount;
    BOOLEAN compileNode(const CsgExpression& expression, int depth);
public:
    CsgMembershipCode();
    // False when the expression is too deep for the stack.
    BOOLEAN compile(const CsgExpression& expression);
    // The answer of CsgRothRayClassifier::isInside.
    BOOLEAN isInside(const ArrayList<BOOLEAN>& states) const;
};

inline BOOLEAN CsgMembershipCode::isInside(const ArrayList<BOOLEAN>& states) const
{
    unsigned long long stack=0;
    const long int n=codes.size();
    for (long int i=0;i<n;++i) {
        const int code=codes.get(i);
        if (code>=0) {
            stack=(stack<<1)|(states.get(code) ? VSDK_ULL(1) : VSDK_ULL(0));
            continue;
        }
        const unsigned long long top=stack&VSDK_ULL(1);
        stack>>=1;
        if (code==UNION_CODE) stack|=top;
        else if (code==INTERSECTION_CODE) stack&=~VSDK_ULL(1)|top;
        else stack&=~top;
    }
    return (stack&VSDK_ULL(1))!=0;
}
#endif
