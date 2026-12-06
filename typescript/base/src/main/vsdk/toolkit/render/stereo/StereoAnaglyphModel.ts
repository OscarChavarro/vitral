import { ColorRgb } from "../../common/color/ColorRgb.js";

/**
Port of `vsdk.toolkit.render.stereo.StereoAnaglyphModel`.

Parameters of the anaglyph stereo strategy: the image of each eye is
combined with a color (red for the left eye and blue for the right eye by
default), either by blending with a constant color (exact colors, the
blending factor is one minus the color) or by masking color channels
(approximated colors: a channel is written if its value is above
`COLOR_MASK_THRESHOLD`).
*/
export class StereoAnaglyphModel {
    public static readonly COLOR_MASK_THRESHOLD: number = 0.5;
    public static readonly DEFAULT_LEFT_COLOR: ColorRgb = new ColorRgb(1, 0, 0);
    public static readonly DEFAULT_RIGHT_COLOR: ColorRgb = new ColorRgb(0, 0, 1);

    private colorBlendMethod: boolean;
    private leftColor: ColorRgb;
    private rightColor: ColorRgb;

    /**
    Color blending method, left eye red and right eye blue.
    */
    public constructor() {
        this.colorBlendMethod = true;
        this.leftColor = StereoAnaglyphModel.DEFAULT_LEFT_COLOR;
        this.rightColor = StereoAnaglyphModel.DEFAULT_RIGHT_COLOR;
    }

    /**
    @param blendColorMethod true for the color blending method, false for
    the color masking method
    @param leftColor color combined with the left eye image
    @param rightColor color combined with the right eye image
    */
    public setBlendingMethod(blendColorMethod: boolean, leftColor: ColorRgb, rightColor: ColorRgb): void {
        this.colorBlendMethod = blendColorMethod;
        this.leftColor = leftColor;
        this.rightColor = rightColor;
    }

    public isColorBlendMethod(): boolean {
        return this.colorBlendMethod;
    }

    public getLeftColor(): ColorRgb {
        return this.leftColor;
    }

    public getRightColor(): ColorRgb {
        return this.rightColor;
    }

    /**
    @param leftEye true for the left eye
    @return the color combined with the image of the eye
    */
    public getEyeColor(leftEye: boolean): ColorRgb {
        return leftEye ? this.leftColor : this.rightColor;
    }

    /**
    @param leftEye true for the left eye
    @return the constant blending color for the eye: one minus its color
    */
    public calculateBlendColor(leftEye: boolean): ColorRgb {
        const c: ColorRgb = this.getEyeColor(leftEye);
        return new ColorRgb(1 - c.r(), 1 - c.g(), 1 - c.b());
    }

    /**
    @param leftEye true for the left eye
    @return red, green and blue write flags of the color mask for the eye
    */
    public calculateColorMask(leftEye: boolean): boolean[] {
        const c: ColorRgb = this.getEyeColor(leftEye);
        return [
            c.r() > StereoAnaglyphModel.COLOR_MASK_THRESHOLD,
            c.g() > StereoAnaglyphModel.COLOR_MASK_THRESHOLD,
            c.b() > StereoAnaglyphModel.COLOR_MASK_THRESHOLD,
        ];
    }
}
