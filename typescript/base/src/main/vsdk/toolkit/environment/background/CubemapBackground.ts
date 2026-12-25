import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import { RGBAImageUncompressed } from "../../media/image/RGBAImageUncompressed.js";
import { Ray } from "../geometry/element/Ray.js";
import { RayHit } from "../geometry/element/RayHit.js";
import { Box } from "../geometry/volume/Box.js";
import { Camera } from "../camera/Camera.js";
import { Background } from "./Background.js";

/** A six-image environment map sampled by casting a ray through a unit cube. */
export class CubemapBackground extends Background {
    /// BORROW: images of the caller, usually in `SimpleScene.addImage`; must outlive this background
    private readonly imagesRef: RGBAImageUncompressed[];
    /// OWN: part of this object; released with it
    private readonly boundingCube = new Box(1, 1, 1);

    /// BORROW: `cameraRef`: camera of the caller; must outlive this background
    /// BORROW: `frontRef`, `rightRef`, `backRef`, `leftRef`, `downRef`, `upRef`: image of the caller, kept in
    /// `imagesRef`; must outlive this background
    public constructor(
        private cameraRef: Camera,
        frontRef: RGBAImageUncompressed,
        rightRef: RGBAImageUncompressed,
        backRef: RGBAImageUncompressed,
        leftRef: RGBAImageUncompressed,
        downRef: RGBAImageUncompressed,
        upRef: RGBAImageUncompressed,
    ) {
        super();
        this.imagesRef = [frontRef, rightRef, backRef, leftRef, downRef, upRef];
    }

    public override colorInDireccion(d: Vector3Dd): ColorRgb {
        const ray = new Ray(new Vector3Dd(), d.normalized());
        const hit = new RayHit();
        if (!this.boundingCube.doIntersectionFirstHit(ray, hit)) return new ColorRgb();

        const plane = this.classifyPlane(hit.getNormal());
        let u = 1 - hit.getU();
        let v = 1 - hit.getV();
        /// BORROW: element of `imagesRef`; valid in this function
        let imageRef: RGBAImageUncompressed;
        switch (plane) {
            case 1:
                imageRef = this.imagesRef[5]!;
                u = 1 - hit.getV();
                v = hit.getU();
                break;
            case 2:
                imageRef = this.imagesRef[4]!;
                u = hit.getV();
                v = 1 - hit.getU();
                break;
            case 3:
                imageRef = this.imagesRef[0]!;
                break;
            case 4:
                imageRef = this.imagesRef[2]!;
                break;
            case 5:
                imageRef = this.imagesRef[1]!;
                break;
            default:
                imageRef = this.imagesRef[3]!;
                break;
        }
        return imageRef.getColorRgbBiLinear(u, v);
    }

    /// BORROW (return): attribute `imagesRef`
    public getImages(): RGBAImageUncompressed[] {
        return this.imagesRef;
    }

    /// BORROW (return): attribute `cameraRef`
    public getCamera(): Camera {
        return this.cameraRef;
    }

    /// BORROW: `cameraRef`: kept in attribute `cameraRef`
    public setCamera(cameraRef: Camera): void {
        this.cameraRef = cameraRef;
    }

    private classifyPlane(normal: Vector3Dd): number {
        const x = Math.abs(normal.x());
        const y = Math.abs(normal.y());
        const z = Math.abs(normal.z());
        if (z >= x && z >= y) return normal.z() >= 0 ? 1 : 2;
        if (y >= x) return normal.y() >= 0 ? 3 : 4;
        return normal.x() >= 0 ? 5 : 6;
    }
}
