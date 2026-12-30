package vsdk.toolkit.render.shaders;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.NormalMap;

public final class CpuTextureSamplingConfig {
    private static volatile double textureOffsetUTexels = -0.5;
    private static volatile double textureOffsetVTexels = -0.5;
    private static final double NORMAL_OFFSET_U_TEXELS = -0.5;
    private static final double NORMAL_OFFSET_V_TEXELS = -0.5;

    private CpuTextureSamplingConfig()
    {
    }

    public static void setTextureOffsetTexels(double uTexels, double vTexels)
    {
        textureOffsetUTexels = uTexels;
        textureOffsetVTexels = vTexels;
    }

    /// BORROW: `textureRef`: valid during the call.
    public static ColorRgb sample(Image textureRef, double u, double v)
    {
        if ( textureRef == null ) {
            return null;
        }
        double du = 0.0;
        double dv = 0.0;
        int width = textureRef.getXSize();
        int height = textureRef.getYSize();
        if ( width > 0 ) {
            du = textureOffsetUTexels / (double)width;
        }
        if ( height > 0 ) {
            dv = textureOffsetVTexels / (double)height;
        }
        return textureRef.getColorRgbBiLinear(u + du, v + dv);
    }

    /// BORROW: `normalMapRef`: valid during the call.
    static Vector3Dd sampleNormal(NormalMap normalMapRef, double u, double v)
    {
        if ( normalMapRef == null ) {
            return null;
        }
        double du = 0.0;
        double dv = 0.0;
        int width = normalMapRef.getXSize();
        int height = normalMapRef.getYSize();
        if ( width > 0 ) {
            du = NORMAL_OFFSET_U_TEXELS / (double)width;
        }
        if ( height > 0 ) {
            dv = NORMAL_OFFSET_V_TEXELS / (double)height;
        }
        return normalMapRef.getNormal(u + du, v + dv);
    }
}
