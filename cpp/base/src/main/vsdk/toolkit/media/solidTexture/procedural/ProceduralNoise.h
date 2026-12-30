#ifndef __PROCEDURAL_NOISE__
#define __PROCEDURAL_NOISE__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableChecksum16.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableSine.h"
#include "vsdk/toolkit/mathCore/statistics/SolidTextureStatistics.h"
/**
[PERL1985] - Ken Perlin, "An Image Synthesizer", SIGGRAPH '85.
Noise field for solid texturing: lattice-based pseudorandom noise()
and differentialNoise() primitives, their fractal turbulence()/differentialTurbulence()
compositions, and the periodic shaping functions (cycloidal, triangleWave) used to
build patterns such as wood, marble, and agate on top of them.
*/
class ProceduralNoise {
  public:
    static constexpr int HASH_TABLE_SIZE = 4096;
    static constexpr int GRADIENT_TABLE_SIZE = 267;

  private:
    static constexpr int MIN_X = -10000; // Ridiculously large scaling offset to ensure positive lattice coords
    static constexpr int MIN_Y = MIN_X;
    static constexpr int MIN_Z = MIN_X;
    static constexpr double REAL_SCALE = (2.0 / 65535.0);

    /// OWN: deleted in `reset`, in the destructor and when `initialize` makes it again.
    short *permutationTable;
    /// OWN: deleted in `reset`, in the destructor and when `initialize` makes it again.
    double *rTable;
    LookUpTableSine sineLookUpTable;
    LookUpTableChecksum16 checksumLookUpTable;
    /// BORROW: counters of the caller, or null; must outlive this object; never deleted here.
    SolidTextureStatistics *solidTextureStatisticsRef;

    static double fabsInline(double x);
    void initTextureTable();
    void initRTable();
    /// BORROW: `vRef`: valid during the call; never deleted here.
    int r(Vector3Dd *vRef) const;
    short hash3d(long a, long b, long c) const;
    double incrSum(int m, double s, double x, double y, double z) const;
    /// BORROW: `xRef`, `yRef`, `zRef`, `ixRef`, `iyRef`, `izRef`, `jxRef`, `jyRef`, `jzRef`,
    /// `sxRef`, `syRef`, `szRef`, `txRef`, `tyRef`, `tzRef`: valid during the call; never deleted
    /// here.
    void setupLattice(double *xRef, double *yRef, double *zRef, long *ixRef, long *iyRef, long *izRef,
        long *jxRef, long *jyRef, long *jzRef, double *sxRef, double *syRef, double *szRef,
        double *txRef, double *tyRef, double *tzRef) const;

  public:
    /// BORROW: `inSolidTextureStatisticsRef`: counters of the caller, or null; must outlive the
    /// noise that keeps them; never deleted here.
    ProceduralNoise(SolidTextureStatistics *inSolidTextureStatisticsRef = nullptr);
    ProceduralNoise(const ProceduralNoise &) = delete;
    ProceduralNoise &operator=(const ProceduralNoise &) = delete;
    ~ProceduralNoise();

    void initialize();
    /**
    Leaves the noise as a new one, without tables until `initialize`, so that
    the objects that refer to it stay valid.
    */
    /// BORROW: `inSolidTextureStatisticsRef`: counters of the caller, or null; must outlive the
    /// noise that keeps them; never deleted here.
    void reset(SolidTextureStatistics *inSolidTextureStatisticsRef);
    double sCurve(double a) const;
    double cycloidal(double value) const;
    double triangleWave(double value) const;
    double noise(double x, double y, double z) const;
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    void differentialNoise(Vector3Dd *resultRef, double x, double y, double z) const;
    double turbulence(double x, double y, double z, int octaves) const;
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    void differentialTurbulence(Vector3Dd *resultRef, double x, double y, double z, int octaves) const;
    /// BORROW (return): table of this object; valid while it lives; never deleted by the caller.
    const short *hashTable() const;
    const LookUpTableChecksum16 &checksumTable() const;
    /// BORROW (return): `GRADIENT_TABLE_SIZE` values of this object, or null before `initialize`;
    /// valid until the next one; never deleted by the caller.
    const double *gradientTable() const;
    const LookUpTableSine &sineTable() const;
};

#endif
