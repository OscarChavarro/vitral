import { VSDK } from "../../common/VSDK.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { RGBAImageUncompressed } from "../../media/image/RGBAImageUncompressed.js";
import { Camera } from "../camera/Camera.js";
import { Background } from "./Background.js";

/** A background image anchored to a camera. */
export class FixedBackground extends Background {
    /// BORROW: `cameraRef`: camera of the caller; must outlive this background
    /// BORROW: `imageRef`: image of the caller; must outlive this background
    public constructor(
        private cameraRef: Camera,
        private imageRef: RGBAImageUncompressed,
    ) {
        super();
    }

    /// BORROW: `imageRef`: kept in attribute `imageRef`
    public setImage(imageRef: RGBAImageUncompressed): void {
        this.imageRef = imageRef;
    }

    /// BORROW (return): attribute `imageRef`
    public getImage(): RGBAImageUncompressed {
        return this.imageRef;
    }

    /**
    The image covers the viewport of the camera: the projector ray of the pixel
    (x, y) gives the texel at the same relative position of the image.

    PRE: updateVectors() must be called on the camera after changing it.
    @param d
    @return color as viewed in given direction from the camera, black if that
    direction does not cross the viewport. All the projectors of an orthogonal
    camera have the same direction, which gives the center of the image.
    */
    public override colorInDireccion(d: Vector3Dd): ColorRgb {
        const right: Vector3Dd = this.cameraRef.getRightWithScale();
        const up: Vector3Dd = this.cameraRef.getUpWithScale();
        const depth: number = d.dotProduct(this.cameraRef.getFront());

        if (depth < VSDK.EPSILON * d.length()) {
            return new ColorRgb();
        }

        // Inverse of CameraRaySampler.generateRay, (u, v) in the range [-0.5, 0.5]
        const u: number = d.dotProduct(right) / (2 * depth * right.dotProduct(right));
        const v: number = d.dotProduct(up) / (2 * depth * up.dotProduct(up));

        if (Math.abs(u) > 0.5 + VSDK.EPSILON || Math.abs(v) > 0.5 + VSDK.EPSILON) {
            return new ColorRgb();
        }
        return this.imageRef.getColorRgbBiLinear(
            FixedBackground.toTexel(u + 0.5, this.imageRef.getXSize()),
            FixedBackground.toTexel(0.5 - v - 1.0 / this.cameraRef.getViewportYSize(), this.imageRef.getYSize()),
        );
    }

    /**
    Image sampling is periodic, so the position is kept between the first and
    the last texel: one border does not bleed in to the opposite one.
    */
    private static toTexel(position: number, size: number): number {
        return Math.max(0.0, Math.min((size - 1) / size, position));
    }

    /// BORROW (return): attribute `cameraRef`
    public getCamera(): Camera {
        return this.cameraRef;
    }
}
