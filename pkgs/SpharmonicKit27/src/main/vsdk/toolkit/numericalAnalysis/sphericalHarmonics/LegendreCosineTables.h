#ifndef __LEGENDRE_COSINE_TABLES__
#define __LEGENDRE_COSINE_TABLES__

class FastCosineTransform;

/**
Precomputed data of the seminaive spherical harmonic transforms for one
bandwidth (SpharmonicKit 2.7 cospmls.c): for every order m < bandwidth,
the cosine series of the associated Legendre functions P(m, l),
m <= l < bandwidth (Gml functions, with sin(theta) factored out, for odd m),
with their always zero coefficients stripped out.

- getForwardTable(m) holds, one degree after the other, the cosine series
  of P(m, m), P(m, m + 1), ..., which the forward transform projects on:

      P(m,m,0)    P(m,m,2)   ... P(m,m,m)
      P(m,m+1,1)  P(m,m+1,3) ... P(m,m+1,m+1)
      P(m,m+2,0)  P(m,m+2,2) ... P(m,m+2,m+2)
      ...

  (P(m,l,j) being the j-th cosine coefficient of P(m, l)).
- getInverseTable(m) holds the same values transposed, as the inverse
  transform evaluates them.

Both tables of order m have getTableSize(m, bandwidth) values. The tables
are either generated from the Legendre recurrence or copied from given
arrays (i.e. EmbeddedLegendreCosineTables); an instance owns its copy, does
not change after construction and can be shared among threads.
*/
class LegendreCosineTables {
  private:
    int bandwidth;
    double *forwardTables;
    double *inverseTables;

    static bool isPowerOfTwo(int value);
    static void generateForwardTable(int bandwidth, int m,
                                     const FastCosineTransform &transform,
                                     double *table, double *workspace);
    static void transposeTable(int bandwidth, int m, const double *table,
                               double *result);
    void release();

  public:
    static const int MINIMUM_BANDWIDTH = 4;
    static const int MAXIMUM_BANDWIDTH = 1024;

    explicit LegendreCosineTables(int bandwidth);
    LegendreCosineTables(int bandwidth, const double *forwardTables,
                         const double *inverseTables);
    ~LegendreCosineTables();
    LegendreCosineTables(const LegendreCosineTables &) = delete;
    LegendreCosineTables &operator=(const LegendreCosineTables &) = delete;

    int getBandwidth() const;
    bool isValid() const;
    int getNumberOfValues() const;
    const double *getForwardTable(int m) const;
    const double *getInverseTable(int m) const;

    static bool isSupportedBandwidth(int bandwidth);
    static int getTableSize(int m, int bandwidth);
    static int getTotalSize(int bandwidth);
    static int getTableStart(int m, int bandwidth);
    static int getDegreeOffset(int m, int l);
    static int getRowSize(int m, int l);
    static int getTransposedRowSize(int row, int m, int bandwidth);
};

#endif
