import type { ColorRgb } from "../../common/color/ColorRgb.js";
import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Image } from "../../media/image/Image.js";
import type { NormalMap } from "../../media/image/NormalMap.js";

export class CpuTextureSamplingConfig {
    private static textureOffsetUTexels = -0.5;
    private static textureOffsetVTexels = -0.5;
    private static readonly NORMAL_OFFSET_U_TEXELS = -0.5;
    private static readonly NORMAL_OFFSET_V_TEXELS = -0.5;

    private constructor() {}

    public static setTextureOffsetTexels(uTexels: number, vTexels: number): void {
        CpuTextureSamplingConfig.textureOffsetUTexels = uTexels;
        CpuTextureSamplingConfig.textureOffsetVTexels = vTexels;
    }

    /// BORROW: `textureRef`: valid during the call
    public static sample(textureRef: Image | null, u: number, v: number): ColorRgb | null {
        if (textureRef === null) {
            return null;
        }
        let du = 0.0;
        let dv = 0.0;
        const width: number = textureRef.getXSize();
        const height: number = textureRef.getYSize();
        if (width > 0) {
            du = CpuTextureSamplingConfig.textureOffsetUTexels / width;
        }
        if (height > 0) {
            dv = CpuTextureSamplingConfig.textureOffsetVTexels / height;
        }
        return textureRef.getColorRgbBiLinear(u + du, v + dv);
    }

    /// BORROW: `normalMapRef`: valid during the call
    public static sampleNormal(normalMapRef: NormalMap | null, u: number, v: number): Vector3Dd | null {
        if (normalMapRef === null) {
            return null;
        }
        let du = 0.0;
        let dv = 0.0;
        const width: number = normalMapRef.getXSize();
        const height: number = normalMapRef.getYSize();
        if (width > 0) {
            du = CpuTextureSamplingConfig.NORMAL_OFFSET_U_TEXELS / width;
        }
        if (height > 0) {
            dv = CpuTextureSamplingConfig.NORMAL_OFFSET_V_TEXELS / height;
        }
        // Java calls the getNormal(double, double) overload, which is getNormalAt here
        return normalMapRef.getNormalAt(u + du, v + dv);
    }
}
