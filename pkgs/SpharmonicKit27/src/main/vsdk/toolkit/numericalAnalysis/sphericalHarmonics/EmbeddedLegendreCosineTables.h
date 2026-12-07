#ifndef __EMBEDDED_LEGENDRE_COSINE_TABLES__
#define __EMBEDDED_LEGENDRE_COSINE_TABLES__

/**
The precomputed Legendre cosine tables for bandwidth 32 that the Vitral
build of SpharmonicKit 2.7 has always carried inside the library, so the
transforms need no data files. They differ from the ones that
LegendreCosineTables generates by less than 1e-13 (they were computed on
another machine); the JNI binding uses them to keep its results unchanged.

Build a LegendreCosineTables from them with:

    LegendreCosineTables tables(EmbeddedLegendreCosineTables::BANDWIDTH,
        EmbeddedLegendreCosineTables::getForwardTables(),
        EmbeddedLegendreCosineTables::getInverseTables());

The tables are constant, so they are safe to share among threads.
*/
class EmbeddedLegendreCosineTables {
  private:
    static const double FORWARD_BANDWIDTH_32[5728];
    static const double INVERSE_BANDWIDTH_32[5728];

  public:
    static const int BANDWIDTH = 32;
    static const int NUMBER_OF_VALUES = 5728;

    static const double *getForwardTables();
    static const double *getInverseTables();
};

/**
Cosine series of the Legendre functions of every order, in the layout of
LegendreCosineTables::getForwardTable().
*/
inline const double *
EmbeddedLegendreCosineTables::getForwardTables()
{
    return FORWARD_BANDWIDTH_32;
}

/**
Transposed cosine series of every order, in the layout of
LegendreCosineTables::getInverseTable().
*/
inline const double *
EmbeddedLegendreCosineTables::getInverseTables()
{
    return INVERSE_BANDWIDTH_32;
}

#endif
