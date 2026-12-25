//= References:                                                             =
//= [NIED1988] Niederreiter, Harald. "Low-discrepancy and low-dispersion    =
//=     sequences". Journal of Number Theory 30(1), 1988, pp. 51-70.        =
//= [BRAT1992] Bratley, Paul, Fox, Bennett L. and Niederreiter, Harald.     =
//=     "Implementation and tests of low-discrepancy sequences". ACM        =
//=     Transactions on Modeling and Computer Simulation 2(3), 1992, pp.    =
//=     195-213.                                                            =
//=     PDF: doc/references/[BRAT1992]_*.pdf                                =
//= [BRAT1994] Bratley, Paul, Fox, Bennett L. and Niederreiter, Harald.     =
//=     "Algorithm 738: Programs to generate Niederreiter's low-discrepancy =
//=     sequences". ACM Transactions on Mathematical Software 20(4), 1994,  =
//=     pp. 494-495.                                                        =
//=     PDF: doc/references/[BRAT1994]_*.pdf                                =
//= [BEKA1999] Bekaert, Philippe. "Hierarchical and Stochastic Algorithms   =
//=     for Radiosity". PhD thesis, Katholieke Universiteit Leuven, 1999.   =

#ifndef __NIEDERREITER_CORE__
#define __NIEDERREITER_CORE__

/**
Shared implementation of the 4D base-2 Niederreiter sequences [NIED1988] of
Niederreiter31 and Niederreiter63, with the generator matrices of [BRAT1994]
given as direction numbers: the point with index n is the xor of the
direction numbers selected by the bits of n + skip. Contrary to [BRAT1992],
the index is not transformed to its Gray code.

The core keeps no state: every method computes its result from its
arguments, so one instance may be shared by any number of threads.
The extensions for hierarchical stochastic radiosity (nextInRange,
foldSample) are Philippe Bekaert's (RenderPark, 1997-2000, see [BEKA1999]).
*/
template<typename IndexType, unsigned Dimension, unsigned NumberOfBits>
class NiederreiterCore {
  private:
    // Position of the bit b in the top 6 bits of (2^b * 0x03f79d71b4ca8b09), a
    // de Bruijn sequence: the index of the lowest set bit without a loop
    static constexpr unsigned char DE_BRUIJN_BIT_INDEX[64] = {
        0, 1, 56, 2, 57, 49, 28, 3, 61, 58, 42, 50, 38, 29, 17, 4, 62, 47, 59, 36,
        45, 43, 51, 22, 53, 39, 33, 30, 24, 18, 12, 5, 63, 55, 48, 27, 60, 41, 37,
        16, 46, 35, 44, 21, 52, 32, 23, 11, 54, 26, 40, 15, 34, 20, 31, 10, 25, 14,
        19, 9, 13, 8, 7, 6
    };

    // Rows of the constant table of direction numbers given to the constructor
    /// BORROW: rows of the constant table of the caller; must outlive this object; never deleted
    /// here.
    const IndexType (*directionNumbersRef)[NumberOfBits];
    IndexType skip;
    IndexType nBitsPow;
    IndexType nBitsPow1;

    /** Index of the lowest 1 bit of x, x > 0 */
    unsigned lowestSetBitIndex(unsigned long long x) const;

    /** Component c of the point with the unskipped index i */
    IndexType component(unsigned c, IndexType i) const;

  public:
    NiederreiterCore(
        const IndexType (&directionNumbers)[Dimension][NumberOfBits],
        IndexType skip,
        IndexType nBitsPow,
        IndexType nBitsPow1);

    /// BORROW: `pointRef`: valid during the call; never deleted here.
    void sample(IndexType n, IndexType pointRef[Dimension]) const;

    /// BORROW: `indexRef`, `pointRef`: valid during the call; never deleted here.
    bool nextInRange(
        IndexType *indexRef,
        int direction,
        int nmsb,
        IndexType msb1,
        IndexType rmsb2,
        IndexType pointRef[Dimension]) const;

    IndexType radicalInverse(IndexType n) const;

    /// BORROW: `xi1Ref`, `xi2Ref`: valid during the call; never deleted here.
    void foldSample(IndexType *xi1Ref, IndexType *xi2Ref) const;
};

template <typename IndexType, unsigned Dimension, unsigned NumberOfBits>
inline
NiederreiterCore<IndexType, Dimension, NumberOfBits>::NiederreiterCore(
    const IndexType (&directionNumbers)[Dimension][NumberOfBits],
    IndexType skip,
    IndexType nBitsPow,
    IndexType nBitsPow1): directionNumbersRef(directionNumbers), skip(skip), nBitsPow(nBitsPow), nBitsPow1(nBitsPow1) {
    static_assert(Dimension == 4, "NiederreiterCore generates 4D points");
    static_assert(NumberOfBits > 0, "NiederreiterCore expects a positive bit width");
}

// Definition of the table, needed when it is used by address (C++11)
template <typename IndexType, unsigned Dimension, unsigned NumberOfBits>
constexpr unsigned char NiederreiterCore<IndexType, Dimension, NumberOfBits>::DE_BRUIJN_BIT_INDEX[64];

template <typename IndexType, unsigned Dimension, unsigned NumberOfBits>
inline unsigned
NiederreiterCore<IndexType, Dimension, NumberOfBits>::lowestSetBitIndex(unsigned long long x) const {
    return DE_BRUIJN_BIT_INDEX[((x & (~x + 1)) * 0x03f79d71b4ca8b09uLL) >> 58];
}

template <typename IndexType, unsigned Dimension, unsigned NumberOfBits>
inline IndexType
NiederreiterCore<IndexType, Dimension, NumberOfBits>::component(unsigned c, IndexType i) const {
    IndexType value = 0;
    while ( i ) {
        value ^= directionNumbersRef[c][lowestSetBitIndex(static_cast<unsigned long long>(i))];
        i &= i - 1;
    }
    return value;
}

template <typename IndexType, unsigned Dimension, unsigned NumberOfBits>
inline void
NiederreiterCore<IndexType, Dimension, NumberOfBits>::sample(IndexType n, IndexType pointRef[Dimension]) const {
    IndexType i = n + skip;
    IndexType p0 = 0;
    IndexType p1 = 0;
    IndexType p2 = 0;
    IndexType p3 = 0;
    // Visit only the 1 bits of i: lowest set bit, then clear it
    while ( i ) {
        const unsigned bitIndex = lowestSetBitIndex(static_cast<unsigned long long>(i));
        p0 ^= directionNumbersRef[0][bitIndex];
        p1 ^= directionNumbersRef[1][bitIndex];
        p2 ^= directionNumbersRef[2][bitIndex];
        p3 ^= directionNumbersRef[3][bitIndex];
        i &= i - 1;
    }
    pointRef[0] = p0;
    pointRef[1] = p1;
    pointRef[2] = p2;
    pointRef[3] = p3;
}

/**
Finds the next point following (direction > 0) or preceding (direction < 0)
the point with index *index, that one included, whose first two components
lie in the dyadic box given by nmsb, msb1 and rmsb2:
- component 0 has the same nmsb most significant bits as the base-2 radical
  inverse of msb1 (component 0 is the radical inverse of the index, so this
  fixes the nmsb least significant bits of the index to msb1);
- component 1 has the same nmsb most significant bits as rmsb2.
Note the difference between the specification of the two: it makes the
search cheap. On success *index holds the index of the point found, its
components are written to point and the result is true. The result is false
when the search runs out of the NumberOfBits-bit index range; then *index
and point are left unchanged
*/
template <typename IndexType, unsigned Dimension, unsigned NumberOfBits>
inline bool
NiederreiterCore<IndexType, Dimension, NumberOfBits>::nextInRange(
    IndexType *indexRef,
    int direction,
    int nmsb,
    IndexType msb1,
    IndexType rmsb2,
    IndexType pointRef[Dimension]) const
{
    IndexType step = static_cast<IndexType>(1) << nmsb;
    const IndexType mask = step - 1;
    const IndexType rmask = mask << (NumberOfBits - nmsb);
    msb1 &= mask;
    rmsb2 &= rmask;

    IndexType i = *indexRef + skip;
    if ( direction >= 0 ) {
        i = (((i & mask) <= msb1 ? i : i + mask) & ~mask) | msb1;
    } else {
        i = (((i & mask) >= msb1 ? i : i - mask) & ~mask) | msb1;
        // Unsigned modular arithmetic: adding step goes down
        step = static_cast<IndexType>(0) - step;
    }

    // Component 1 of the candidate i; then only bits from nmsb up change
    IndexType c = i;
    IndexType component1 = component(1, i);
    bool inRange = false;
    while ( !inRange ) {
        IndexType diff = (i ^ c) >> nmsb;
        unsigned bitIndex = static_cast<unsigned>(nmsb);
        while ( diff ) {
            if ( diff & 1 ) {
                component1 ^= directionNumbersRef[1][bitIndex];
            }
            diff >>= 1;
            bitIndex++;
        }
        c = i;
        i += step;
        if ( i >= nBitsPow ) {
            return false;
        }
        inRange = (component1 & rmask) == rmsb2;
    }

    sample(c - skip, pointRef);
    *indexRef = c - skip;
    return true;
}

/**
The NumberOfBits-bit base-2 radical inverse of n: its bits mirrored
*/
template <typename IndexType, unsigned Dimension, unsigned NumberOfBits>
inline IndexType
NiederreiterCore<IndexType, Dimension, NumberOfBits>::radicalInverse(IndexType n) const {
    IndexType inv = 0;
    IndexType f = nBitsPow1;
    while ( n ) {
        if ( n & 1 ) {
            inv |= f;
        }
        f >>= 1;
        n >>= 1;
    }
    return inv;
}

/**
Folds a point of the unit square onto the standard triangle (0, 0), (1, 0),
(0, 1), keeping the dyadic stratification: at each bit level where both
coordinates have a 1, the lower bits of both are mirrored. The two least
significant bits are set to 01 first, so the point is not on a cell boundary
*/
template <typename IndexType, unsigned Dimension, unsigned NumberOfBits>
inline void
NiederreiterCore<IndexType, Dimension, NumberOfBits>::foldSample(IndexType *xi1Ref, IndexType *xi2Ref) const {
    IndexType u = *xi1Ref;
    IndexType v = *xi2Ref;
    IndexType d;
    IndexType m;

    u = (u & ~3) | 1;
    v = (v & ~3) | 1;
    d = (u & v) & ~1; // 1s where folding is needed

    m = nBitsPow; // Marks most significant bits
    while ( d ) {
        if ( d & nBitsPow1 ) {
            u = (u & m) | (~(u - 1) & ~m);
            v = (v & m) | (~(v - 1) & ~m);
        }
        m |= m >> 1;
        d <<= 1;
    }

    *xi1Ref = u;
    *xi2Ref = v;
}

#endif
