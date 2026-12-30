package vsdk.toolkit.environment.material;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;

/**
Surface material made of Phong lobes, as MGF scenes describe materials: an
optional reflection lobe, an optional transmission lobe, an optional emission
lobe, an optional color texture that replaces the diffuse reflection, a name
and a sidedness (one-sided surfaces scatter and emit on their front only).

It answers the integrated quantities a radiosity solver consumes:
scatteredPower (reflectance plus transmittance by component) and emittance
by component, and the directional ones a raytracer consumes: evaluation,
sampling from supplied variates and the density of a direction, for the
scattering (reflection, transmission and the texture, which scatters as a
diffuse reflector whose albedo is the texture color) and for the emission
(diffuse only). Their conventions are PhongLobe's; the arithmetic is
RenderPark's, so results are bit-identical to its split BSDF and Phong EDF.

Media. Transmission needs the refraction index on both sides of the
surface: the directional scattering functions take the materials of the
medium the ray comes from (inMedium) and of the one beyond (outMedium), and
read their getRefractionIndex(). A null medium in evaluation and sampling
has the index 0 (RenderPark's unset index); in densityOf it has the vacuum
index 1. A material without transmission lobe has the vacuum index.

Ownership and copies. The material owns its lobes and its name; the texture
is shared and read-only. Construction adopts the lobes passed in (null for
an absent lobe). The material is immutable once built, so one instance can
be read from any number of threads. copy() is a deep copy of the lobes and
the name that shares the texture. The geometric transforms of Material do not
change a surface material and return the material itself.

Output parameters (`density`, `survival`, `radiance`) are one-element
holders; where cpp accepts a null pointer, a null holder is accepted.
*/
public class PhongMaterial implements Material {
    /**
    The texture color replaces this component of the scattered power
    when a texture is present.
    */
    public static final int TEXTURED_COMPONENT = ScatteringComponent.REFLECTION_DIFFUSE;

    // Scattering below which nothing is sampled (RenderPark's EPSILON)
    private static final double NO_SCATTERING = 1e-6;

    /** The part of the scattering a first variate chose */
    private enum SampledPart { TEXTURE_PART, REFLECTION_PART, TRANSMISSION_PART, ABSORPTION }

    private final String name;
    private final boolean sided;
    /// OWN: part of this object; released with it.
    private final PhongLobe reflection;
    /// OWN: part of this object; released with it.
    private final PhongLobe transmission;
    /// OWN: part of this object; released with it.
    private final PhongLobe emission;
    /// SHARED: read-only texture owned by whoever loaded it; must outlive every material that uses
    /// it.
    private final Texture textureRef;
    private final double storedRefractionIndexReal;
    private final double storedRefractionIndexImaginary;

    /// OWN: `inReflection`, `inTransmission`, `inEmission`: ownership passes to this material;
    /// released with it; may be null.
    /// SHARED: `inTextureRef`: read-only texture of whoever loaded it, kept in `textureRef`; must
    /// outlive this material; may be null.
    public PhongMaterial(
        String inName,
        PhongLobe inReflection,
        PhongLobe inTransmission,
        PhongLobe inEmission,
        Texture inTextureRef,
        boolean inSided)
    {
        this(inName, inReflection, inTransmission, inEmission, inTextureRef, inSided, 1.0, 0.0);
    }

    /** As above, with the complex refraction index of the transmission lobe */
    /// OWN: `inReflection`, `inTransmission`, `inEmission`: ownership passes to this material;
    /// released with it; may be null.
    /// SHARED: `inTextureRef`: read-only texture of whoever loaded it, kept in `textureRef`; must
    /// outlive this material; may be null.
    public PhongMaterial(
        String inName,
        PhongLobe inReflection,
        PhongLobe inTransmission,
        PhongLobe inEmission,
        Texture inTextureRef,
        boolean inSided,
        double inRefractionIndexReal,
        double inRefractionIndexImaginary)
    {
        name = inName != null ? inName : "";
        sided = inSided;
        reflection = inReflection;
        transmission = inTransmission;
        emission = inEmission;
        textureRef = inTextureRef;
        storedRefractionIndexReal = inRefractionIndexReal;
        storedRefractionIndexImaginary = inRefractionIndexImaginary;
    }

    private static boolean isFiniteColor(ColorRgb color)
    {
        return Double.isFinite((double)((color.getR() + color.getG() + color.getB()) / 3.0));
    }

    /// BORROW: `lobeRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    private static PhongLobe copyLobe(PhongLobe lobeRef)
    {
        return lobeRef != null ? new PhongLobe(lobeRef) : null;
    }

    private static double averageOf(ColorRgb color)
    {
        return (color.getR() + color.getG() + color.getB()) / 3.0;
    }

    /** Refraction index of a medium in evaluation and sampling: 0 when unknown */
    /// BORROW: `mediumRef`: valid during the call.
    private static double sampledIndex(PhongMaterial mediumRef)
    {
        return mediumRef != null ? mediumRef.getRefractionIndex() : 0.0;
    }

    /** Refraction index of a medium in densityOf: vacuum when unknown */
    /// BORROW: `mediumRef`: valid during the call.
    private static double densityIndex(PhongMaterial mediumRef)
    {
        return mediumRef != null ? mediumRef.getRefractionIndex() : 1.0;
    }

    /** Direction sampled within the chosen part, and its density there (0 when none) */
    /// BORROW: `reflectionRef`, `transmissionRef`, `densityRef`: valid during the call.
    private static Vector3Dd sampleWithinPart(
        SampledPart part,
        PhongLobe reflectionRef,
        PhongLobe transmissionRef,
        Vector3Dd normal,
        Vector3Dd in,
        double inIndex,
        double outIndex,
        int reflectionComponents,
        int transmissionComponents,
        double x1,
        double x2,
        double[] densityRef)
    {
        switch ( part ) {
          case TEXTURE_PART:
            return new ScatteringFrame(normal).sampleCosine(x1, x2, densityRef);
          case REFLECTION_PART:
            if ( reflectionRef != null ) {
                return reflectionRef.reflectionSample(in, normal, false, reflectionComponents, x1, x2, densityRef);
            }
            break;
          case TRANSMISSION_PART:
            if ( transmissionRef != null ) {
                return transmissionRef.transmissionSample(
                    inIndex, outIndex, in, normal, false, transmissionComponents, x1, x2, densityRef);
            }
            break;
          case ABSORPTION:
            break;
        }
        densityRef[0] = 0.0;
        return new Vector3Dd(0.0, 0.0, 0.0);
    }

    /** Density of the texture's diffuse scattering: cos / pi */
    private static double textureDensity(Vector3Dd out, Vector3Dd normal)
    {
        return ScatteringArithmetic.dot(normal, out) / Math.PI;
    }

    public String getName()
    {
        return name;
    }

    public boolean isSided()
    {
        return sided;
    }

    public boolean isTextured()
    {
        return textureRef != null;
    }

    public boolean hasEmission()
    {
        return emission != null;
    }

    /// BORROW (return): attribute `reflection`.
    public PhongLobe getReflection()
    {
        return reflection;
    }

    /// BORROW (return): attribute `transmission`.
    public PhongLobe getTransmission()
    {
        return transmission;
    }

    /// BORROW (return): attribute `emission`.
    public PhongLobe getEmission()
    {
        return emission;
    }

    /// SHARED (return): read-only texture of whoever loaded it, or null.
    public Texture getTexture()
    {
        return textureRef;
    }

    /**
    Real part of the refraction index seen by a ray that crosses the
    surface: the transmission lobe's, 1 (vacuum) without one
    */
    public double getRefractionIndex()
    {
        return transmission != null ? storedRefractionIndexReal : 1.0;
    }

    /** Imaginary part of the transmission lobe's refraction index, 0 without one */
    public double getRefractionIndexImaginary()
    {
        return transmission != null ? storedRefractionIndexImaginary : 0.0;
    }

    /**
    Approximate real refraction index equivalent to the complex one
    (getRefractionIndex(), getRefractionIndexImaginary()), with the same
    normal-incidence Fresnel reflectance (Graphics Gems II, p. 289)
    */
    public double getGeometricRefractionIndex()
    {
        final double real = getRefractionIndex();
        final double imaginary = getRefractionIndexImaginary();
        double f1 = real - 1.0;
        f1 = f1 * f1 + imaginary * imaginary;
        double f2 = real + 1.0;
        f2 = f2 * f2 + imaginary * imaginary;
        final double sqrtF = Math.sqrt(f1 / f2);
        return (1.0 + sqrtF) / (1.0 - sqrtF);
    }

    /** Stored refraction index, also without transmission lobe (for persistence) */
    public double getStoredRefractionIndexReal()
    {
        return storedRefractionIndexReal;
    }

    public double getStoredRefractionIndexImaginary()
    {
        return storedRefractionIndexImaginary;
    }

    /**
    Integrated reflectance plus transmittance of the requested components
    (ScatteringComponent mask covering both lobes). When the material is
    textured and TEXTURED_COMPONENT is requested, the texture color at
    textureCoordinate (its x and y) is added first and that component is
    then left out of the reflection lobe. A null textureCoordinate means
    the coordinate is unknown: a warning is reported and the texture adds
    nothing.
    */
    /// BORROW: `textureCoordinateRef`: valid during the call.
    public ColorRgb scatteredPower(int components, Vector3Dd textureCoordinateRef)
    {
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;

        if ( textureRef != null && (components & TEXTURED_COMPONENT) != 0 ) {
            if ( textureCoordinateRef == null ) {
                Logger.reportMessage(this, Logger.WARNING, "scatteredPower", "Couldn't get texture coordinates");
            }
            else {
                final ColorRgb textureColor = textureRef.evaluateColor(textureCoordinateRef.x(), textureCoordinateRef.y());
                r += textureColor.getR();
                g += textureColor.getG();
                b += textureColor.getB();
            }
            components &= ~TEXTURED_COMPONENT;
        }

        if ( reflection != null ) {
            final ColorRgb reflectance = reflection.integrated(ScatteringComponent.reflectionComponents(components));
            if ( !isFiniteColor(reflectance) ) {
                Logger.reportMessage(this, Logger.FATAL_ERROR, "scatteredPower", "Reflectance is not finite");
            }
            r += reflectance.getR();
            g += reflectance.getG();
            b += reflectance.getB();
        }

        if ( transmission != null ) {
            final ColorRgb transmittance = transmission.integrated(ScatteringComponent.transmissionComponents(components));
            if ( !isFiniteColor(transmittance) ) {
                Logger.reportMessage(this, Logger.FATAL_ERROR, "scatteredPower", "Transmittance is not finite");
            }
            r += transmittance.getR();
            g += transmittance.getG();
            b += transmittance.getB();
        }

        return new ColorRgb(r, g, b);
    }

    /**
    Integrated emittance of the requested components (ScatteringComponent
    DIFFUSE, GLOSSY, SPECULAR), black when the material does not emit.
    */
    public ColorRgb emittance(int components)
    {
        if ( emission == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        return emission.integrated(components);
    }

    /** Texture color at the point; black without texture or texture coordinate (reported) */
    private ColorRgb textureColor(SurfaceShadingPoint point)
    {
        if ( textureRef == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        if ( !point.hasTextureCoordinate() ) {
            Logger.reportMessage(this, Logger.WARNING, "textureColor", "Couldn't get texture coordinates");
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        return textureRef.evaluateColor(point.getTextureCoordinate().x(), point.getTextureCoordinate().y());
    }

    /**
    Average albedos of the texture, of the reflection without the textured
    component, and of the transmission, and the components left to each lobe
    (one-element output holders)
    */
    /// BORROW: `texturePartRef`, `reflectionPartRef`, `transmissionPartRef`,
    /// `reflectionComponentsRef`, `transmissionComponentsRef`: valid during the call.
    private void samplingProbabilities(
        SurfaceShadingPoint point,
        int components,
        double[] texturePartRef,
        double[] reflectionPartRef,
        double[] transmissionPartRef,
        int[] reflectionComponentsRef,
        int[] transmissionComponentsRef)
    {
        texturePartRef[0] = 0.0;
        if ( textureRef != null && (components & TEXTURED_COMPONENT) != 0 ) {
            texturePartRef[0] = averageOf(textureColor(point));
            components &= ~TEXTURED_COMPONENT;
        }
        reflectionComponentsRef[0] = ScatteringComponent.reflectionComponents(components);
        transmissionComponentsRef[0] = ScatteringComponent.transmissionComponents(components);
        reflectionPartRef[0] = reflection != null ? averageOf(reflection.integrated(reflectionComponentsRef[0])) : 0.0;
        transmissionPartRef[0] = transmission != null ? averageOf(transmission.integrated(transmissionComponentsRef[0])) : 0.0;
    }

    /**
    Scattering (BSDF) value for the requested components (ScatteringComponent
    mask over both lobes). The transmission part is added only when the
    material has a reflection lobe, as RenderPark does.
    */
    /// BORROW: `inMediumRef`, `outMediumRef`: valid during the call.
    public ColorRgb scatteringEvaluate(
        SurfaceShadingPoint point,
        PhongMaterial inMediumRef,
        PhongMaterial outMediumRef,
        Vector3Dd in,
        Vector3Dd out,
        int components)
    {
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;
        if ( !point.hasShadingNormal() ) {
            Logger.reportMessage(this, Logger.WARNING, "scatteringEvaluate", "Couldn't determine shading normal");
            return new ColorRgb(r, g, b);
        }
        final Vector3Dd normal = point.getShadingNormal();

        if ( textureRef != null && (components & TEXTURED_COMPONENT) != 0 ) {
            final double textureValue = 1.0 / Math.PI;
            final ColorRgb color = textureColor(point);
            r += textureValue * color.getR();
            g += textureValue * color.getG();
            b += textureValue * color.getB();
            components &= ~TEXTURED_COMPONENT;
        }

        if ( reflection != null ) {
            final ColorRgb reflected = reflection.reflectionEvaluate(
                in, out, normal, ScatteringComponent.reflectionComponents(components));
            r += reflected.getR();
            g += reflected.getG();
            b += reflected.getB();
            if ( transmission != null ) {
                final ColorRgb transmitted = transmission.transmissionEvaluate(
                    sampledIndex(inMediumRef), sampledIndex(outMediumRef), in, out, normal,
                    ScatteringComponent.transmissionComponents(components));
                r += transmitted.getR();
                g += transmitted.getG();
                b += transmitted.getB();
            }
            else {
                r += 0.0;
                g += 0.0;
                b += 0.0;
            }
        }
        return new ColorRgb(r, g, b);
    }

    /**
    Samples a scattered direction: the first variate chooses the texture,
    the reflection or the transmission in proportion to their average
    albedos (and absorption, with Russian roulette), then the chosen part
    samples the direction; density[0] is the density of the direction summed
    over all parts, 0 when no direction was produced
    */
    /// BORROW: `inMediumRef`, `outMediumRef`, `densityRef`: valid during the call.
    public Vector3Dd scatteringSample(
        SurfaceShadingPoint point,
        PhongMaterial inMediumRef,
        PhongMaterial outMediumRef,
        Vector3Dd in,
        boolean russianRoulette,
        int components,
        double x1,
        double x2,
        double[] densityRef)
    {
        densityRef[0] = 0;
        if ( !point.hasShadingNormal() ) {
            Logger.reportMessage(this, Logger.WARNING, "scatteringSample", "Couldn't determine shading normal");
            return new Vector3Dd(0.0, 0.0, 1.0);
        }
        final Vector3Dd normal = point.getShadingNormal();

        final double[] texturePartHolder = {0.0};
        final double[] reflectionPartHolder = {0.0};
        final double[] transmissionPartHolder = {0.0};
        final int[] reflectionComponentsHolder = {0};
        final int[] transmissionComponentsHolder = {0};
        samplingProbabilities(point, components, texturePartHolder, reflectionPartHolder, transmissionPartHolder,
            reflectionComponentsHolder, transmissionComponentsHolder);
        double texturePart = texturePartHolder[0];
        double reflectionPart = reflectionPartHolder[0];
        double transmissionPart = transmissionPartHolder[0];
        final int reflectionComponents = reflectionComponentsHolder[0];
        final int transmissionComponents = transmissionComponentsHolder[0];
        final double scattering = texturePart + reflectionPart + transmissionPart;
        if ( scattering < NO_SCATTERING ) {
            return new Vector3Dd(0.0, 0.0, 0.0);
        }

        if ( !russianRoulette ) {
            // No absorption: the parts are normalized
            texturePart /= scattering;
            reflectionPart /= scattering;
            transmissionPart /= scattering;
        }

        // The first variate chooses the part, then is rescaled into [0, 1)
        SampledPart mode = SampledPart.ABSORPTION;
        if ( x1 < texturePart ) {
            mode = SampledPart.TEXTURE_PART;
            x1 /= texturePart;
        }
        else {
            x1 -= texturePart;
            if ( x1 < reflectionPart ) {
                mode = SampledPart.REFLECTION_PART;
                x1 /= reflectionPart;
            }
            else {
                x1 -= reflectionPart;
                if ( x1 < transmissionPart ) {
                    mode = SampledPart.TRANSMISSION_PART;
                    x1 /= transmissionPart;
                }
            }
        }

        final double inIndex = sampledIndex(inMediumRef);
        final double outIndex = sampledIndex(outMediumRef);

        final double[] p = {0.0};
        final Vector3Dd out = sampleWithinPart(
            mode, reflection, transmission, normal, in, inIndex, outIndex,
            reflectionComponents, transmissionComponents, x1, x2, p);
        if ( mode == SampledPart.ABSORPTION ) {
            densityRef[0] = 0;
            return out;
        }
        if ( p[0] < NO_SCATTERING ) {
            return out;
        }
        densityRef[0] = (mode == SampledPart.TEXTURE_PART ? texturePart : mode == SampledPart.REFLECTION_PART ? reflectionPart : transmissionPart) * p[0];

        // Density of the same direction through the parts not chosen
        if ( mode != SampledPart.TEXTURE_PART ) {
            p[0] = textureDensity(out, normal);
            densityRef[0] += texturePart * p[0];
        }
        final double[] survival = {0.0};
        if ( mode != SampledPart.REFLECTION_PART ) {
            if ( reflection == null ) {
                p[0] = 0.0;
            }
            else {
                reflection.reflectionDensity(in, out, normal, reflectionComponents, p, survival);
            }
            densityRef[0] += reflectionPart * p[0];
        }
        if ( mode != SampledPart.TRANSMISSION_PART ) {
            if ( transmission == null ) {
                p[0] = 0.0;
            }
            else {
                transmission.transmissionDensity(inIndex, outIndex, in, out, normal, transmissionComponents, p, survival);
            }
            densityRef[0] += transmissionPart * p[0];
        }
        return out;
    }

    /**
    Density with which scatteringSample (without Russian roulette)
    produces `out`, and the survival probability of the roulette
    */
    /// BORROW: `inMediumRef`, `outMediumRef`, `densityRef`, `survivalRef`: valid during the call.
    public void scatteringDensity(
        SurfaceShadingPoint point,
        PhongMaterial inMediumRef,
        PhongMaterial outMediumRef,
        Vector3Dd in,
        Vector3Dd out,
        int components,
        double[] densityRef,
        double[] survivalRef)
    {
        densityRef[0] = survivalRef[0] = 0.0;
        if ( !point.hasShadingNormal() ) {
            Logger.reportMessage(this, Logger.WARNING, "scatteringDensity", "Couldn't determine shading normal");
            return;
        }
        final Vector3Dd normal = point.getShadingNormal();

        final double[] texturePart = {0.0};
        final double[] reflectionPart = {0.0};
        final double[] transmissionPart = {0.0};
        final int[] reflectionComponents = {0};
        final int[] transmissionComponents = {0};
        samplingProbabilities(point, components, texturePart, reflectionPart, transmissionPart,
            reflectionComponents, transmissionComponents);
        final double scattering = texturePart[0] + reflectionPart[0] + transmissionPart[0];
        if ( scattering < NO_SCATTERING ) {
            return;
        }
        survivalRef[0] = scattering;

        final double inIndex = densityIndex(inMediumRef);
        final double outIndex = densityIndex(outMediumRef);
        final double[] p = {textureDensity(out, normal)};
        final double[] pSurvival = {0.0};
        densityRef[0] = texturePart[0] * p[0];
        if ( reflection == null ) {
            p[0] = 0.0;
        }
        else {
            reflection.reflectionDensity(in, out, normal, reflectionComponents[0], p, pSurvival);
        }
        densityRef[0] += reflectionPart[0] * p[0];
        if ( transmission == null ) {
            p[0] = 0.0;
        }
        else {
            transmission.transmissionDensity(inIndex, outIndex, in, out, normal, transmissionComponents[0], p, pSurvival);
        }
        densityRef[0] += transmissionPart[0] * p[0];
        densityRef[0] /= scattering;
    }

    /**
    scatteringEvaluate of each requested component on its own, into
    componentValues[i] for component 1 << i (black for the others, six
    entries); returns their sum
    */
    /// BORROW: `inMediumRef`, `outMediumRef`, `componentValuesRef`: valid during the call.
    public ColorRgb scatteringEvaluateComponents(
        SurfaceShadingPoint point,
        PhongMaterial inMediumRef,
        PhongMaterial outMediumRef,
        Vector3Dd in,
        Vector3Dd out,
        int components,
        ColorRgb[] componentValuesRef)
    {
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;
        for ( int i = 0; i < 2 * ScatteringComponent.COMPONENTS_PER_LOBE; i++ ) {
            final int component = 1 << i;
            if ( (components & component) != 0 ) {
                componentValuesRef[i] = scatteringEvaluate(point, inMediumRef, outMediumRef, in, out, component);
                r += componentValuesRef[i].getR();
                g += componentValuesRef[i].getG();
                b += componentValuesRef[i].getB();
            }
            else {
                componentValuesRef[i] = new ColorRgb(0.0, 0.0, 0.0);
            }
        }
        return new ColorRgb(r, g, b);
    }

    /**
    Emitted radiance into `out` of the requested emission components (only
    the diffuse one emits: Kd / pi), and, when density is not null, the
    density of `out` under emissionSample. Black when the point or its
    normal is unknown (reported), or `out` is below the surface.
    */
    /// BORROW: `pointRef`, `densityRef`: valid during the call.
    public ColorRgb emissionEvaluate(
        SurfaceShadingPoint pointRef,
        Vector3Dd out,
        int components,
        double[] densityRef)
    {
        if ( densityRef != null ) {
            densityRef[0] = 0.0;
        }
        if ( pointRef == null || !pointRef.hasShadingNormal() ) {
            Logger.reportMessage(this, Logger.WARNING, "emissionEvaluate", "Couldn't determine shading normal");
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        final double cosL = ScatteringArithmetic.dot(out, pointRef.getShadingNormal());
        if ( cosL < 0.0 || emission == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        if ( (components & ScatteringComponent.DIFFUSE) != 0 ) {
            // kd = Kd / pi, with 1 / pi in single precision as RenderPark stores it
            final double toRadiance = 1.00 / Math.PI;
            if ( densityRef != null ) {
                densityRef[0] = cosL / Math.PI;
            }
            return new ColorRgb(
                0.0 + toRadiance * emission.getDiffuse().getR(),
                0.0 + toRadiance * emission.getDiffuse().getG(),
                0.0 + toRadiance * emission.getDiffuse().getB());
        }
        return new ColorRgb(0.0, 0.0, 0.0);
    }

    /**
    Samples an emitted direction (cosine distributed around the normal when
    the diffuse component is requested; (0, 0, 1) otherwise or when the
    normal is unknown); the radiance along it and its density go to the
    non-null holders
    */
    /// BORROW: `pointRef`, `radianceRef`, `densityRef`: valid during the call.
    public Vector3Dd emissionSample(
        SurfaceShadingPoint pointRef,
        int components,
        double xi1,
        double xi2,
        ColorRgb[] radianceRef,
        double[] densityRef)
    {
        if ( radianceRef != null ) {
            radianceRef[0] = new ColorRgb(0.0, 0.0, 0.0);
        }
        if ( densityRef != null ) {
            densityRef[0] = 0.0;
        }
        if ( (components & ScatteringComponent.DIFFUSE) == 0 ) {
            return new Vector3Dd(0.0, 0.0, 1.0);
        }
        if ( pointRef == null || !pointRef.hasShadingNormal() ) {
            Logger.reportMessage(this, Logger.WARNING, "emissionSample", "Couldn't determine shading normal");
            return new Vector3Dd(0.0, 0.0, 1.0);
        }
        final double[] sampleDensity = {0.0};
        final Vector3Dd direction = new ScatteringFrame(pointRef.getShadingNormal()).sampleCosine(xi1, xi2, sampleDensity);
        if ( densityRef != null ) {
            densityRef[0] = sampleDensity[0];
        }
        if ( radianceRef != null && emission != null ) {
            final double toRadiance = 1.0 / Math.PI;
            radianceRef[0] = new ColorRgb(
                toRadiance * emission.getDiffuse().getR(),
                toRadiance * emission.getDiffuse().getG(),
                toRadiance * emission.getDiffuse().getB());
        }
        return direction;
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public Material copy()
    {
        return new PhongMaterial(name, copyLobe(reflection), copyLobe(transmission), copyLobe(emission), textureRef, sided,
            storedRefractionIndexReal, storedRefractionIndexImaginary);
    }

    /// BORROW: `vectorRef`: valid during the call.
    /// BORROW (return): this object.
    @Override
    public Material translate(Vector3Dd vectorRef)
    {
        return this;
    }

    /// BORROW: `vectorRef`: valid during the call.
    /// BORROW (return): this object.
    @Override
    public Material rotate(Vector3Dd vectorRef)
    {
        return this;
    }

    /// BORROW: `vectorRef`: valid during the call.
    /// BORROW (return): this object.
    @Override
    public Material scale(Vector3Dd vectorRef)
    {
        return this;
    }
}
