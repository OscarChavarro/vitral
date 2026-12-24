#ifndef __CSG_MEMBERSHIP_CODE__
#define __CSG_MEMBERSHIP_CODE__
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
    static const int MAXIMUM_DEPTH = 64;
    static const int UNION_CODE = -1;
    static const int INTERSECTION_CODE = -2;
    static const int DIFFERENCE_CODE = -3;
    java::ArrayList<int> codes;
    int leafCount;
    bool compileNode(const CsgExpression& expression, int depth);
public:
    CsgMembershipCode();
    // False when the expression is too deep for the stack.
    bool compile(const CsgExpression& expression);
    // The answer of CsgRothRayClassifier::isInside.
    bool isInside(const java::ArrayList<bool>& states) const;
};

inline bool CsgMembershipCode::isInside(const java::ArrayList<bool>& states) const
{
    unsigned long long stack=0;
    const long int n=codes.size();
    for (long int i=0;i<n;++i) {
        const int code=codes.get(i);
        if (code>=0) {
            stack=(stack<<1)|(states.get(code) ? 1ULL : 0ULL);
            continue;
        }
        const unsigned long long top=stack&1ULL;
        stack>>=1;
        if (code==UNION_CODE) stack|=top;
        else if (code==INTERSECTION_CODE) stack&=~1ULL|top;
        else stack&=~top;
    }
    return (stack&1ULL)!=0;
}
#endif
