package vsdk.toolkit.render.illumination;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.render.shaders.CpuTextureSamplingConfig;

/**
The schemes of indirect illumination that a renderer combines: their
contributions are added in the order of the composition. An empty
composition contributes nothing.

The composition owns its providers (a copy copies them), and reading it
does not change it, so one composition can be read from many threads.
*/
public class IndirectIlluminationComposition {
    /// OWN: the elements belong to this object; released with it, or in
    /// `IndirectIlluminationComposition.deleteProviders`.
    private final ArrayList<IndirectIlluminationProvider> providers;

    public IndirectIlluminationComposition()
    {
        providers = new ArrayList<>();
    }

    public IndirectIlluminationComposition(IndirectIlluminationComposition other)
    {
        providers = new ArrayList<>();
        copyProvidersFrom(other);
    }

    /**
    The C++ assignment operator: replaces the providers by copies of those
    of `other`.
    @param other composition to copy
    */
    public void assign(IndirectIlluminationComposition other)
    {
        if ( this != other ) {
            deleteProviders();
            copyProvidersFrom(other);
        }
    }

    private void copyProvidersFrom(IndirectIlluminationComposition other)
    {
        for ( int i = 0; i < other.providers.size(); i++ ) {
            providers.add(other.providers.get(i).copy());
        }
    }

    private void deleteProviders()
    {
        providers.clear();
    }

    /**
    Adds `provider` at the end, and takes its ownership.
    @param provider the scheme to add (null is ignored)
    */
    /// OWN: `provider`: ownership passes to this composition; released with it.
    public void add(IndirectIlluminationProvider provider)
    {
        if ( provider != null ) {
            providers.add(provider);
        }
    }

    public int size()
    {
        return providers.size();
    }

    /// BORROW (return): element of `providers`.
    public IndirectIlluminationProvider get(int index)
    {
        return providers.get(index);
    }

    /**
    @return true when one of the providers carries the direct diffuse transport
    */
    public boolean includesDirectDiffuse()
    {
        for ( int i = 0; i < providers.size(); i++ ) {
            if ( providers.get(i).includesDirectDiffuse() ) {
                return true;
            }
        }
        return false;
    }

    /**
    @param query the surface point
    @return the sum, over the providers, of their irradiance times the
    reflectance of the material that each one names
    */
    public ColorRgb evaluateContribution(IndirectIlluminationQuery query)
    {
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;
        for ( int i = 0; i < providers.size(); i++ ) {
            /// BORROW: element of `providers`; valid in this method.
            IndirectIlluminationProvider providerRef = providers.get(i);
            ColorRgb irradiance = providerRef.evaluateIrradiance(query);
            ColorRgb reflectance = reflectanceOf(providerRef.getReflectance(), query);
            r += reflectance.r() * irradiance.r();
            g += reflectance.g() * irradiance.g();
            b += reflectance.b() * irradiance.b();
        }
        return new ColorRgb(r, g, b);
    }

    /**
    @return the coefficient of the material of `query` that `reflectance` names
    */
    private static ColorRgb reflectanceOf(
        IndirectIlluminationReflectance reflectance,
        IndirectIlluminationQuery query)
    {
        /// BORROW: result of `IndirectIlluminationQuery.getMaterial`; valid in this method.
        SimpleMaterial materialRef = query.getMaterial();
        if ( materialRef == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        if ( reflectance == IndirectIlluminationReflectance.AMBIENT_COEFFICIENT ) {
            return materialRef.getAmbientReference();
        }
        ColorRgb diffuse = materialRef.getDiffuseReference();
        /// BORROW: result of `IndirectIlluminationQuery.getHit`; valid in this method.
        RayHit hitRef = query.getHit();
        if ( hitRef != null && query.getTexture() != null ) {
            // The same texel the direct diffuse term of the shaders reads
            diffuse = diffuse.multiply(CpuTextureSamplingConfig.sample(query.getTexture(), hitRef.getU(), 1 - hitRef.getV()));
        }
        return diffuse;
    }
}
