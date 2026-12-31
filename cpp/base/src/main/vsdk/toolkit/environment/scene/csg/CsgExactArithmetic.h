#ifndef __CSG_EXACT_ARITHMETIC__
#define __CSG_EXACT_ARITHMETIC__
// Exact comparisons of finite binary64 expressions using dyadic integer limbs.
// Unsupported arithmetic environments or out-of-range intermediates return false.
class CsgExactArithmetic {
private:
    static bool decompose(double value, unsigned long long& significand, int& exponent);
    /// BORROW: `positiveRef`, `negativeRef`: valid during the call; never deleted here.
    static bool addProduct(unsigned long long* positiveRef, unsigned long long* negativeRef,
        double a, double b, bool negate);
    /// BORROW: `targetRef`: valid during the call; never deleted here.
    static bool addWord(unsigned long long* targetRef, int index, unsigned long long word);
public:
    /**
    @param magnitude finite positive number
    @return its true binary exponent, also for a subnormal number (-1074 for
    java::Double::MIN_VALUE), where java::Math::getExponent gives -1023
    */
    static int binaryExponent(double magnitude);
    /// BORROW: `aRef`, `bRef`, `cRef`, `dRef`: valid during the call; never deleted here.
    static bool equalSumProducts(const double* aRef, const double* bRef, const double* cRef, const double* dRef, int count);
    static bool equalProducts(double a, double b, double c, double d);
    static bool equalAffine(double a, double b, double c, double d, double e, double f);
};
#endif
