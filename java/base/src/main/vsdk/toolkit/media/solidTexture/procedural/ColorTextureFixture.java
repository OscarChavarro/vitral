package vsdk.toolkit.media.solidTexture.procedural;

import vsdk.toolkit.common.color.ColorRgba;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.palette.RGBAColorPalette;
import vsdk.toolkit.media.solidTexture.TextureUtils;

public final class ColorTextureFixture
{
    /// BORROW: noise of the caller; must outlive this object.
    private final ProceduralNoise proceduralNoiseRef;
    /// BORROW: object of the caller; must outlive this one.
    private final TextureUtils textureUtilsRef;

    /// BORROW: `inProceduralNoiseRef`: noise of the caller; must outlive this object.
    /// BORROW: `inTextureUtilsRef`: object of the caller; must outlive this one.
    public ColorTextureFixture(ProceduralNoise inProceduralNoiseRef, TextureUtils inTextureUtilsRef)
    {
        proceduralNoiseRef = inProceduralNoiseRef;
        textureUtilsRef = inTextureUtilsRef;
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void agate(double x, double y, double z, int octaves, RGBAColorPalette colorMapRef, ColorRgba colorRef)
    {
        double noise = proceduralNoiseRef.cycloidal(
            1.3 * proceduralNoiseRef.turbulence(x, y, z, octaves) + 1.1 * z) + 1.0;
        noise *= 0.5;
        noise = Math.pow(noise, 0.77);

        if ( addMappedColor(colorRef, colorMapRef, noise) ) {
            return;
        }

        double hue = 1.0 - noise;
        if ( noise < 0.5 ) {
            add(colorRef, 1.0 - noise / 10.0, 1.0 - noise / 5.0, hue, 0.0);
        }
        else if ( noise < 0.6 ) {
            add(colorRef, 0.9, 0.7, hue, 0.0);
        }
        else {
            add(colorRef, 0.6 + hue, 0.3 + hue, hue, 0.0);
        }
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void bozo(double x, double y, double z, double turbulence, int octaves,
                     RGBAColorPalette colorMapRef, ColorRgba colorRef)
    {
        if ( turbulence != 0.0 ) {
            Vector3Dd t = proceduralNoiseRef.differentialTurbulence(x, y, z, octaves);
            x += t.x() * turbulence;
            y += t.y() * turbulence;
            z += t.z() * turbulence;
        }

        double noise = proceduralNoiseRef.noise(x, y, z);
        if ( addMappedColor(colorRef, colorMapRef, noise) ) {
            return;
        }
        if ( noise < 0.4 ) {
            add(colorRef, 1.0, 1.0, 1.0, 0.0);
        }
        else if ( noise < 0.6 ) {
            add(colorRef, 0.0, 1.0, 0.0, 0.0);
        }
        else if ( noise < 0.8 ) {
            add(colorRef, 0.0, 0.0, 1.0, 0.0);
        }
        else {
            add(colorRef, 1.0, 0.0, 0.0, 0.0);
        }
    }

    /// BORROW: `colorRef`, `color1Ref`, `color2Ref`: valid during the call.
    public void brick(double x, double y, double z, ColorRgba colorRef,
                      ColorRgba color1Ref, ColorRgba color2Ref, double mortar)
    {
        double xr = Math.abs(x % 1.0);
        double yr = Math.abs(y % 1.0);
        double zr = Math.abs(z % 1.0);
        colorRef.set(color2Ref);
        if ( xr > 0.0 && xr < mortar ) {
            colorRef.set(color1Ref);
            return;
        }
        if ( yr > 0.0 && yr < mortar ) {
            colorRef.set(color1Ref);
            return;
        }
        if ( zr > 0.0 && zr < mortar ) {
            colorRef.set(color1Ref);
        }
    }

    /// BORROW: `colorRef`, `color1Ref`, `color2Ref`: valid during the call.
    public void checker(double x, double y, double z, ColorRgba colorRef,
                        ColorRgba color1Ref, ColorRgba color2Ref, double smallTolerance)
    {
        x += smallTolerance;
        y += smallTolerance;
        z += smallTolerance;
        int index = (int)(TextureUtils.floorInline(x) + TextureUtils.floorInline(y) + TextureUtils.floorInline(z));
        add(colorRef, ((index & 1) != 0) ? color1Ref : color2Ref);
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void gradient(double x, double y, double z, double turbulence,
                         RGBAColorPalette colorMapRef, Vector3Dd textureGradient,
                         int octaves, ColorRgba colorRef)
    {
        if ( turbulence != 0.0 ) {
            Vector3Dd t = proceduralNoiseRef.differentialTurbulence(x, y, z, octaves);
            x += t.x() * turbulence;
            y += t.y() * turbulence;
            z += t.z() * turbulence;
        }
        if ( colorMapRef == null ) {
            return;
        }

        double value = 0.0;
        if ( textureGradient.x() != 0.0 ) {
            x = TextureUtils.fabsInline(x);
            value += x - TextureUtils.floorInline(x);
        }
        if ( textureGradient.y() != 0.0 ) {
            y = TextureUtils.fabsInline(y);
            value += y - TextureUtils.floorInline(y);
        }
        if ( textureGradient.z() != 0.0 ) {
            z = TextureUtils.fabsInline(z);
            value += z - TextureUtils.floorInline(z);
        }
        value = value > 1.0 ? value % 1.0 : value;
        addMappedColor(colorRef, colorMapRef, value);
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void granite(double x, double y, double z, RGBAColorPalette colorMapRef, ColorRgba colorRef)
    {
        double noise = 0.0;
        double freq = 1.0;
        for ( int i = 0; i < 6; freq *= 2.0, i++ ) {
            double temp = 0.5 - proceduralNoiseRef.noise(x * 4.0 * freq, y * 4.0 * freq, z * 4.0 * freq);
            noise += TextureUtils.fabsInline(temp) / freq;
        }
        if ( !addMappedColor(colorRef, colorMapRef, noise) ) {
            add(colorRef, noise, noise, noise, 0.0);
        }
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void marble(double x, double y, double z, double turbulence, int octaves,
                       RGBAColorPalette colorMapRef, ColorRgba colorRef)
    {
        double noise = proceduralNoiseRef.triangleWave(
            x + proceduralNoiseRef.turbulence(x, y, z, octaves) * turbulence);
        if ( addMappedColor(colorRef, colorMapRef, noise) ) {
            return;
        }
        if ( noise < 0.0 ) {
            add(colorRef, 0.9, 0.8, 0.8, 0.0);
        }
        else if ( noise < 0.9 ) {
            double hue = 0.8 - noise * 0.8;
            add(colorRef, 0.9, hue, hue, 0.0);
        }
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void spotted(double x, double y, double z, RGBAColorPalette colorMapRef, ColorRgba colorRef)
    {
        double noise = proceduralNoiseRef.noise(x, y, z);
        if ( !addMappedColor(colorRef, colorMapRef, noise) ) {
            add(colorRef, noise, noise, noise, 0.0);
        }
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void wood(double x, double y, double z, double turbulence, int octaves,
                     RGBAColorPalette colorMapRef, ColorRgba colorRef)
    {
        Vector3Dd t = proceduralNoiseRef.differentialTurbulence(x, y, z, octaves);
        double pointX = proceduralNoiseRef.cycloidal((x + t.x()) * turbulence) + x;
        double pointY = proceduralNoiseRef.cycloidal((y + t.y()) * turbulence) + y;
        double noise = proceduralNoiseRef.triangleWave(new Vector3Dd(pointX, pointY, 0.0).length());

        if ( addMappedColor(colorRef, colorMapRef, noise) ) {
            return;
        }
        if ( noise > 0.6 ) {
            add(colorRef, 0.4, 0.133, 0.066, 0.0);
        }
        else {
            add(colorRef, 0.666, 0.312, 0.2, 0.0);
        }
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void leopard(double x, double y, double z, double turbulence, int octaves,
                        RGBAColorPalette colorMapRef, ColorRgba colorRef)
    {
        if ( turbulence != 0.0 ) {
            Vector3Dd t = proceduralNoiseRef.differentialTurbulence(x, y, z, octaves);
            x += t.x() * turbulence;
            y += t.y() * turbulence;
            z += t.z() * turbulence;
        }
        double temp = (Math.sin(x) + Math.sin(y) + Math.sin(z)) / 3.0;
        double noise = temp * temp;
        if ( !addMappedColor(colorRef, colorMapRef, noise) ) {
            add(colorRef, noise, noise, noise, 0.0);
        }
    }

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call.
    public void onion(double x, double y, double z, double turbulence, int octaves,
                      RGBAColorPalette colorMapRef, ColorRgba colorRef)
    {
        if ( turbulence != 0.0 ) {
            Vector3Dd t = proceduralNoiseRef.differentialTurbulence(x, y, z, octaves);
            x += t.x() * turbulence;
            y += t.y() * turbulence;
            z += t.z() * turbulence;
        }
        double noise = Math.sqrt(x * x + y * y + z * z) % 1.0;
        if ( !addMappedColor(colorRef, colorMapRef, noise) ) {
            add(colorRef, noise, noise, noise, 0.0);
        }
    }

    /// BORROW: `colorMapRef`: valid during the call.
    private boolean addMappedColor(ColorRgba color, RGBAColorPalette colorMapRef, double value)
    {
        if ( colorMapRef == null ) {
            return false;
        }
        ColorRgba newColor = new ColorRgba();
        TextureUtils.computeColor(newColor, colorMapRef, value);
        add(color, newColor);
        return true;
    }

    private static void add(ColorRgba color, ColorRgba v)
    {
        add(color, v.getR(), v.getG(), v.getB(), v.getA());
    }

    private static void add(ColorRgba color, double r, double g, double b, double a)
    {
        color.setR(color.getR() + r);
        color.setG(color.getG() + g);
        color.setB(color.getB() + b);
        color.setA(color.getA() + a);
    }
}
