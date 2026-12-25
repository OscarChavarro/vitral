package vsdk.toolkit.io.geometry.mgf;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.material.PhongLobe;
import vsdk.toolkit.environment.material.PhongMaterial;

/**
Turns an MGF material into a VITRAL PhongMaterial: each component's (x, y)
and value become RGB in a color space (clipped to its gamut), the
reflectances and transmittances are scaled down when they add up to 1 or
more, the emittance goes from lumens to watts through the luminous efficacy
of its own color (the "ed" page), a roughness a becomes the Phong exponent
(0.6 / a)^2, and the index of refraction is kept for transmitting materials
only.
Two options change the conversion: the emittance through the color space's
white efficacy instead (RenderPark's conversion before 2026-12-09), and the
Phong exponent of the MGF application notes, off by default (owner decisions
D6 and D7 of rpkCpp doc/mgfPlan.md).
*/
public class MgfMaterialConverter {
    private Cie colorSpace;
    private boolean monochrome;
    private boolean emittanceByColorEfficacy;
    private boolean mgfNotesPhongExponent;
    private final double epsilon;

    // RGB of the default Cie, in color
    public MgfMaterialConverter()
    {
        colorSpace = new Cie();
        monochrome = false;
        emittanceByColorEfficacy = true;
        mgfNotesPhongExponent = false;
        epsilon = VSDK.EPSILON;
    }

    /** RGB color space MGF colors (CIE xy) are converted into */
    public Cie getColorSpace()
    {
        return colorSpace;
    }

    public void setColorSpace(Cie value)
    {
        colorSpace = value;
    }

    /** Colors become greys of the same luminance */
    public boolean isMonochrome()
    {
        return monochrome;
    }

    public void setMonochrome(boolean value)
    {
        monochrome = value;
    }

    /** "ed" goes from lumens to watts with the efficacy of its own color
    (its spectrum), as the "ed" page says (the default); false uses the
    color space's white efficacy (Cie.WHITE_EFFICACY_LUMENS_PER_WATT by
    default) instead */
    public boolean isEmittanceByColorEfficacy()
    {
        return emittanceByColorEfficacy;
    }

    public void setEmittanceByColorEfficacy(boolean value)
    {
        emittanceByColorEfficacy = value;
    }

    /** A roughness a gives the Phong exponent 2 / a^2, the conversion of the
    MGF application notes ("Converting between Phong specular power and
    Gaussian roughness"), instead of (0.6 / a)^2 */
    public boolean isMgfNotesPhongExponent()
    {
        return mgfNotesPhongExponent;
    }

    public void setMgfNotesPhongExponent(boolean value)
    {
        mgfNotesPhongExponent = value;
    }

    /// BORROW: `warningsRef`: valid during the call.
    private static void warn(MgfWarningReporter warningsRef, String message)
    {
        if ( warningsRef != null ) {
            warningsRef.warning(message);
        }
    }

    /**
    Returns true if the color was desaturated during clipping against the
    monitor gamut
    */
    /// BORROW: `rgbRef`: valid during the call.
    private static boolean clipGamut(double[] rgbRef)
    {
        // Really SHOULD desaturate instead of just clipping!
        boolean desaturated = false;
        for ( int i = 0; i < 3; i++ ) {
            if ( rgbRef[i] < 0.0 ) {
                rgbRef[i] = 0.0;
                desaturated = true;
            }
        }
        return desaturated;
    }

    /**
    The largest of the RGB samples. Every wavelength of the visible spectrum
    should be checked; as a first approximation only the three primaries are
    */
    private static double colorMax(ColorRgb color)
    {
        double[] samples = {color.getR(), color.getG(), color.getB()};
        double mx = -Double.MAX_VALUE;
        for ( int i = 0; i < 3; i++ ) {
            if ( samples[i] > mx ) {
                mx = samples[i];
            }
        }
        return mx;
    }

    /**
    Specular power = (0.6 / roughness)^2, or 2 / roughness^2 with the MGF
    notes' conversion; 0 for a smooth surface
    */
    private double phongExponent(double roughness)
    {
        if ( roughness == 0.0 ) {
            return 0.0;
        }
        if ( mgfNotesPhongExponent ) {
            return 2.0 / (roughness * roughness);
        }
        double n = 0.6 / roughness;
        return n * n;
    }

    /**
    Lumens per watt of an emittance of the given color
    */
    /// BORROW: `warningsRef`: valid during the call.
    private double edEfficacyInLumensPerWatt(MgfColor color, MgfWarningReporter warningsRef)
    {
        if ( !emittanceByColorEfficacy ) {
            return colorSpace.getEfficacyInLumensPerWatt();
        }
        double efficacyInLumensPerWatt = color.withRepresentation(MgfColor.EFFICACY_IS_SET).getEfficacyInLumensPerWatt();
        if ( efficacyInLumensPerWatt <= epsilon ) {
            warn(warningsRef, "emittance color without luminous efficacy ... using the color space's");
            return colorSpace.getEfficacyInLumensPerWatt();
        }
        return efficacyInLumensPerWatt;
    }

    /**
    The RGB of an MGF color of the given value
    */
    /// BORROW: `warningsRef`: valid during the call.
    private ColorRgb convertColor(MgfColor color, double intensity, MgfWarningReporter warningsRef)
    {
        double[] xyz = new double[3];
        double[] rgb = new double[3];
        MgfColor xy = color.withRepresentation(MgfColor.XY_IS_SET);
        if ( xy.getChromaticityY() > epsilon ) {
            xyz[0] = xy.getChromaticityX() / xy.getChromaticityY() * intensity;
            xyz[1] = 1.0 * intensity;
            xyz[2] = (1.0 - xy.getChromaticityX() - xy.getChromaticityY()) / xy.getChromaticityY() * intensity;
        }
        else {
            warn(warningsRef, "invalid color specification (Y<=0) ... setting to black");
            xyz[0] = 0.0;
            xyz[1] = 0.0;
            xyz[2] = 0.0;
        }
        if ( xyz[0] < 0.0 || xyz[1] < 0.0 || xyz[2] < 0.0 ) {
            warn(warningsRef, "invalid color specification (negative CIE XYZ components) ... clipping to zero");
            for ( int i = 0; i < 3; i++ ) {
                if ( xyz[i] < 0.0 ) {
                    xyz[i] = 0.0;
                }
            }
        }
        colorSpace.transformColorFromXYZ2RGB(xyz, rgb);
        if ( clipGamut(rgb) ) {
            warn(warningsRef, "color desaturated during gamut clipping");
        }
        return new ColorRgb(rgb[0], rgb[1], rgb[2]);
    }

    private ColorRgb grayOf(ColorRgb color)
    {
        double gray = colorSpace.spectrumGray(color.getR(), color.getG(), color.getB());
        return new ColorRgb(gray, gray, gray);
    }

    // The new material is the caller's. warnings may be null
    /// BORROW: `definitionRef`, `warningsRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public PhongMaterial convert(MgfMaterialDefinition definitionRef, MgfWarningReporter warningsRef)
    {
        MgfMaterial material = definitionRef.getMaterial();
        // Intensities and chromaticities to RGB: "ed" is in lumens / m^2, the
        // reflectances and transmittances have no units
        ColorRgb edInLumensPerSquareMeter = convertColor(material.getDiffuseEmission().getColor(), material.getDiffuseEmission().getValue(), warningsRef);
        ColorRgb Rd = convertColor(material.getDiffuseReflection().getColor(), material.getDiffuseReflection().getValue(), warningsRef);
        ColorRgb Td = convertColor(material.getDiffuseTransmission().getColor(), material.getDiffuseTransmission().getValue(), warningsRef);
        ColorRgb Rs = convertColor(material.getSpecularReflection().getColor(), material.getSpecularReflection().getValue(), warningsRef);
        ColorRgb Ts = convertColor(material.getSpecularTransmission().getColor(), material.getSpecularTransmission().getValue(), warningsRef);

        // Check/correct range of reflectances and transmittances
        double a = colorMax(Rd.add(Rs));
        if ( a > 1.0 - epsilon ) {
            warn(warningsRef, "invalid material specification: total reflectance shall be < 1");
            a = (1.0 - epsilon) / a;
            Rd = Rd.multiply(a);
            Rs = Rs.multiply(a);
        }
        a = colorMax(Td.add(Ts));
        if ( a > 1.0 - epsilon ) {
            warn(warningsRef, "invalid material specification: total transmittance shall be < 1");
            a = (1.0 - epsilon) / a;
            Td = Td.multiply(a);
            Ts = Ts.multiply(a);
        }

        // Convert lumen / m^2 to W / m^2
        ColorRgb edInWattsPerSquareMeter = edInLumensPerSquareMeter.multiply(
            1.0 / edEfficacyInLumensPerWatt(material.getDiffuseEmission().getColor(), warningsRef));
        ColorRgb esInWattsPerSquareMeter = new ColorRgb(0.0, 0.0, 0.0);

        if ( monochrome ) {
            edInWattsPerSquareMeter = grayOf(edInWattsPerSquareMeter);
            esInWattsPerSquareMeter = grayOf(esInWattsPerSquareMeter);
            Rd = grayOf(Rd);
            Rs = grayOf(Rs);
            Td = grayOf(Td);
            Ts = grayOf(Ts);
        }

        /// OWN: handed to `emission`.
        PhongLobe emission = null;
        if ( !edInWattsPerSquareMeter.isBlack() || !esInWattsPerSquareMeter.isBlack() ) {
            emission = new PhongLobe(edInWattsPerSquareMeter, esInWattsPerSquareMeter, 0.0);
        }
        /// OWN: handed to `reflection`.
        PhongLobe reflection = null;
        if ( !Rd.isBlack() || !Rs.isBlack() ) {
            reflection = new PhongLobe(Rd, Rs, phongExponent(material.getSpecularReflection().getRoughness()));
        }
        /// OWN: handed to `transmission`.
        PhongLobe transmission = null;
        double refractionIndexReal = 1.0;
        double refractionIndexImaginary = 0.0;
        if ( !Td.isBlack() || !Ts.isBlack() ) {
            transmission = new PhongLobe(Td, Ts, phongExponent(material.getSpecularTransmission().getRoughness()));
            refractionIndexReal = material.getRefractionIndexReal();
            refractionIndexImaginary = material.getRefractionIndexImaginary();
        }
        return new PhongMaterial(
            definitionRef.getName(),
            reflection,
            transmission,
            emission,
            null,
            definitionRef.isSided(),
            refractionIndexReal,
            refractionIndexImaginary);
    }
}
