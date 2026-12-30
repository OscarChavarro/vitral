package vsdk.toolkit.media.solidTexture.procedural;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.solidTexture.TextureUtils;

public final class BumpTextureFixture
{
    /// BORROW: noise of the caller; must outlive this object.
    private final ProceduralNoise proceduralNoiseRef;
    /// BORROW: object of the caller; must outlive this one.
    private final TextureUtils textureUtilsRef;

    /// BORROW: `inProceduralNoiseRef`: noise of the caller; must outlive this object.
    /// BORROW: `inTextureUtilsRef`: object of the caller; must outlive this one.
    public BumpTextureFixture(ProceduralNoise inProceduralNoiseRef, TextureUtils inTextureUtilsRef)
    {
        proceduralNoiseRef = inProceduralNoiseRef;
        textureUtilsRef = inTextureUtilsRef;
    }

    /// BORROW: `normalRef`: valid during the call.
    public Vector3Dd ripples(double x, double y, double z, double bumpAmount,
                             double frequency, double phase, int numberOfWaves,
                             Vector3Dd normalRef)
    {
        Vector3Dd out = normalRef;
        for ( int i = 0; i < numberOfWaves; i++ ) {
            Vector3Dd point = new Vector3Dd(x, y, z).subtract(textureUtilsRef.waveSources()[i]);
            double length = point.dotProduct(point);
            if ( length == 0.0 ) {
                length = 1.0;
            }
            length = Math.sqrt(length);
            double index = length * frequency + phase;
            double scalar = proceduralNoiseRef.cycloidal(index) * bumpAmount;
            point = point.multiply(scalar / length / numberOfWaves);
            out = out.add(point);
        }
        return out.normalized();
    }

    /// BORROW: `normalRef`: valid during the call.
    public void ripples(double x, double y, double z, double bumpAmount,
                        double frequency, double phase, int numberOfWaves,
                        Vector3Dd[] normalRef)
    {
        normalRef[0] = ripples(x, y, z, bumpAmount, frequency, phase, numberOfWaves, normalRef[0]);
    }

    /// BORROW: `normalRef`: valid during the call.
    public Vector3Dd waves(double x, double y, double z, double bumpAmount,
                           double frequency, double phase, int numberOfWaves,
                           Vector3Dd normalRef)
    {
        Vector3Dd out = normalRef;
        for ( int i = 0; i < numberOfWaves; i++ ) {
            Vector3Dd point = new Vector3Dd(x, y, z).subtract(textureUtilsRef.waveSources()[i]);
            double length = point.dotProduct(point);
            if ( length == 0.0 ) {
                length = 1.0;
            }
            length = Math.sqrt(length);
            double index = length * frequency * textureUtilsRef.waveFrequency()[i] + phase;
            double scalar = proceduralNoiseRef.cycloidal(index) * bumpAmount / textureUtilsRef.waveFrequency()[i];
            point = point.multiply(scalar / length / numberOfWaves);
            out = out.add(point);
        }
        return out.normalized();
    }

    /// BORROW: `normalRef`: valid during the call.
    public void waves(double x, double y, double z, double bumpAmount,
                      double frequency, double phase, int numberOfWaves,
                      Vector3Dd[] normalRef)
    {
        normalRef[0] = waves(x, y, z, bumpAmount, frequency, phase, numberOfWaves, normalRef[0]);
    }

    /// BORROW: `normalRef`: valid during the call.
    public Vector3Dd bumps(double x, double y, double z, double bumpAmount, Vector3Dd normalRef)
    {
        if ( bumpAmount == 0.0 ) {
            return normalRef;
        }
        Vector3Dd bumpTurbulence = proceduralNoiseRef.differentialNoise(x, y, z).multiply(bumpAmount);
        return normalRef.add(bumpTurbulence).normalized();
    }

    /// BORROW: `normalRef`: valid during the call.
    public void bumps(double x, double y, double z, double bumpAmount, Vector3Dd[] normalRef)
    {
        normalRef[0] = bumps(x, y, z, bumpAmount, normalRef[0]);
    }

    /// BORROW: `normalRef`: valid during the call.
    public Vector3Dd dents(double x, double y, double z, double bumpAmount, Vector3Dd normalRef)
    {
        if ( bumpAmount == 0.0 ) {
            return normalRef;
        }
        double noise = proceduralNoiseRef.noise(x, y, z);
        noise = noise * noise * noise * bumpAmount;
        Vector3Dd stuccoTurbulence = proceduralNoiseRef.differentialNoise(x, y, z).multiply(noise);
        return normalRef.add(stuccoTurbulence).normalized();
    }

    /// BORROW: `normalRef`: valid during the call.
    public void dents(double x, double y, double z, double bumpAmount, Vector3Dd[] normalRef)
    {
        normalRef[0] = dents(x, y, z, bumpAmount, normalRef[0]);
    }

    /// BORROW: `normalRef`: valid during the call.
    public Vector3Dd wrinkles(double x, double y, double z, double bumpAmount, Vector3Dd normalRef)
    {
        if ( bumpAmount == 0.0 ) {
            return normalRef;
        }
        double rx = 0.0;
        double ry = 0.0;
        double rz = 0.0;
        for ( int i = 0; i < 10; i++ ) {
            double scale = Math.pow(2.0, i);
            Vector3Dd value = proceduralNoiseRef.differentialNoise(x * scale, y * scale, z * scale);
            rx += TextureUtils.fabsInline(value.x() / scale);
            ry += TextureUtils.fabsInline(value.y() / scale);
            rz += TextureUtils.fabsInline(value.z() / scale);
        }
        Vector3Dd result = new Vector3Dd(rx, ry, rz).multiply(bumpAmount);
        return normalRef.add(result).normalized();
    }

    /// BORROW: `normalRef`: valid during the call.
    public void wrinkles(double x, double y, double z, double bumpAmount, Vector3Dd[] normalRef)
    {
        normalRef[0] = wrinkles(x, y, z, bumpAmount, normalRef[0]);
    }
}
