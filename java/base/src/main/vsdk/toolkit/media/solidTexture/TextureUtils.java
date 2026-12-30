package vsdk.toolkit.media.solidTexture;

import vsdk.toolkit.common.color.ColorRgba;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.statistics.SolidTextureStatistics;
import vsdk.toolkit.media.palette.RGBAColorPalette;
import vsdk.toolkit.media.solidTexture.procedural.ProceduralNoise;

public final class TextureUtils
{
    private static final long WAVE_RANDOM_MASK = 0x7fffl;
    private static final float WAVE_RANDOM_DIVISOR = (float)WAVE_RANDOM_MASK;

    /// OWN: part of this object; released with it.
    private ProceduralNoise proceduralNoise;
    private double[] frequencyInstance;
    private Vector3Dd[] waveSourcesInstance;

    public TextureUtils()
    {
        proceduralNoise = null;
        frequencyInstance = new double[0];
        waveSourcesInstance = new Vector3Dd[0];
    }

    /// BORROW: `statsRef`: counters of the caller, or null; must outlive the noise that keeps them.
    public TextureUtils(SolidTextureStatistics statsRef)
    {
        this();
        proceduralNoise = new ProceduralNoise(statsRef);
    }

    /// BORROW: `statsRef`: counters of the caller, or null; must outlive the noise that keeps them.
    public void initialize(SolidTextureStatistics statsRef)
    {
        // The same object is kept: the texture fixtures refer to it
        if ( proceduralNoise == null ) {
            proceduralNoise = new ProceduralNoise(statsRef);
        }
        else {
            proceduralNoise.reset(statsRef);
        }
    }

    public ProceduralNoise getProceduralNoise()
    {
        if ( proceduralNoise == null ) {
            proceduralNoise = new ProceduralNoise();
        }
        return proceduralNoise;
    }

    public static double floorInline(double x)
    {
        return Math.floor(x);
    }

    public static double fabsInline(double x)
    {
        return x < 0.0 ? 0.0 - x : x;
    }

    /// BORROW (return): storage of this object, or null; valid until `initializeNoise` or its end.
    public double[] waveFrequency()
    {
        return frequencyInstance;
    }

    /// BORROW (return): storage of this object, or null; valid until `initializeNoise` or its end.
    public Vector3Dd[] waveSources()
    {
        return waveSourcesInstance;
    }

    /// BORROW: `colorRef`, `colorMapRef`: valid during the call.
    public static void computeColor(ColorRgba colorRef, RGBAColorPalette colorMapRef, double value)
    {
        colorRef.set(colorMapRef.evalLinear(value));
    }

    public void initializeNoise(int numberOfWaves)
    {
        /// BORROW: result of `TextureUtils.getProceduralNoise`; valid in this method.
        ProceduralNoise noiseRef = getProceduralNoise();
        noiseRef.initialize();
        CRandom random = new CRandom(0L);
        for ( int i = 0; i < 4096; i++ ) {
            random.next();
        }
        frequencyInstance = new double[numberOfWaves];
        waveSourcesInstance = new Vector3Dd[numberOfWaves];

        for ( int i = 0; i < numberOfWaves; i++ ) {
            Vector3Dd point = noiseRef.differentialNoise(i, 0.0, 0.0).normalized();
            waveSourcesInstance[i] = point;
            frequencyInstance[i] = (random.next() & WAVE_RANDOM_MASK) / WAVE_RANDOM_DIVISOR + 0.01;
        }
    }

    private static final class CRandom
    {
        private long state;

        CRandom(long seed)
        {
            state = seed & 0x7fffffffL;
        }

        int next()
        {
            state = (state * 1103515245L + 12345L) & 0x7fffffffL;
            return (int)((state >>> 16) & 0x7fffL);
        }
    }
}
