import { ImageOperations } from "../../media/image/ImageOperations.js";
import { Vector3Df } from "../../mathCore/linealAlgebra/Vector3Df.js";
import { RGBAPixel } from "../../media/image/RGBAPixel.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { RGBAImageUncompressed } from "../../media/image/RGBAImageUncompressed.js";
import { Ray } from "../geometry/element/Ray.js";
import { RayHit } from "../geometry/element/RayHit.js";
import { Box } from "../geometry/volume/Box.js";
import { Camera } from "../camera/Camera.js";
import { Background } from "./Background.js";

/**
Background defined by the six faces of a cube map, as somebody inside the cube
sees each one: front (+y), right (+x), back (-y), left (-x), down (-z) and up
(+z). The bottom of the up image and the top of the down image are next to the
front one. Images and camera are referenced, not owned.
*/
export class CubeMapBackground extends Background {
    public static readonly SIDE_COUNT = 6;
    // Places in the array of images
    public static readonly FRONT = 0;
    public static readonly RIGHT = 1;
    public static readonly BACK = 2;
    public static readonly LEFT = 3;
    public static readonly DOWN = 4;
    public static readonly UP = 5;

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

    /** @return color as viewed in given direction */
    public override colorInDireccion(d: Vector3Dd): ColorRgb {
        const ray = new Ray(new Vector3Dd(), d.normalized());
        const hit = new RayHit();
        if (!this.boundingCube.doIntersectionFirstHit(ray, hit)) return new ColorRgb();

        const plane = this.classifyPlane(hit.getNormal());
        let u = 1 - hit.getU();
        let v = 1 - hit.getV();
        /// BORROW: element of `imagesRef`; valid in this function
        let imageRef: RGBAImageUncompressed | undefined;
        switch (plane) {
            case 1:
                imageRef = this.imagesRef[CubeMapBackground.UP];
                u = 1 - hit.getV();
                v = hit.getU();
                break;
            case 2:
                imageRef = this.imagesRef[CubeMapBackground.DOWN];
                u = hit.getV();
                v = 1 - hit.getU();
                break;
            case 3:
                imageRef = this.imagesRef[CubeMapBackground.FRONT];
                break;
            case 4:
                imageRef = this.imagesRef[CubeMapBackground.BACK];
                break;
            case 5:
                imageRef = this.imagesRef[CubeMapBackground.RIGHT];
                break;
            default:
                imageRef = this.imagesRef[CubeMapBackground.LEFT];
                break;
        }
        if (!imageRef) return new ColorRgb();
        return imageRef.getColorRgbBiLinear(u, v);
    }

    /** @return array of 6 images: front, right, back, left, down and up */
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

    /**
    The pixel seen in a direction, with bilinear interpolation between the
    centers of the pixels of its image. It never goes out of that image, while
    `colorInDireccion` mixes each border with the opposite one.
    @param direction not null, of any length
    @return black and transparent if the image is missing
    */
    /// OWN (return): new object; the caller holds it.
    public sampleInsideImage(direction: Vector3Df): RGBAPixel {
        const f = Math.fround;
        const x = f(direction.x()),
            y = f(direction.y()),
            z = f(direction.z());
        const ax = Math.abs(x),
            ay = Math.abs(y),
            az = Math.abs(z);
        let side: number, right: number, up: number;
        if (ay >= az && ay >= ax) {
            side = y < 0 ? CubeMapBackground.BACK : CubeMapBackground.FRONT;
            right = f((y < 0 ? -x : x) / ay);
            up = f(z / ay);
        } else if (ax > az) {
            side = x > 0 ? CubeMapBackground.RIGHT : CubeMapBackground.LEFT;
            right = f((x > 0 ? -y : y) / ax);
            up = f(z / ax);
        } else {
            side = z > 0 ? CubeMapBackground.UP : CubeMapBackground.DOWN;
            right = f(x / az);
            up = f((z > 0 ? -y : y) / az);
        }
        const image = this.imagesRef[side];
        if (!image || !Number.isFinite(right)) return new RGBAPixel(0, 0, 0, 0);
        const lastX = image.getXSize() - 1,
            lastY = image.getYSize() - 1;
        const column = f(f(right + 1) * 0.5 * lastX),
            row = f(f(up + 1) * 0.5 * lastY);
        const left = Math.floor(column),
            bottom = Math.floor(row);
        const dx = f(column - left),
            dy = f(row - bottom);
        const pixel = (i: number, j: number) =>
            image.getPixel(Math.min(lastX, left + i), lastY - Math.min(lastY, bottom + j));
        const a = pixel(0, 0),
            b = pixel(1, 0),
            c = pixel(0, 1),
            d = pixel(1, 1);
        const mix = (first: number, second: number, fraction: number) =>
            f(f(first * f(1 - fraction)) + f(second * fraction));
        const channel = (read: (p: RGBAPixel) => number) =>
            Math.trunc(f(mix(mix(read(a), read(b), dx), mix(read(c), read(d), dx), dy) + 0.5));
        return new RGBAPixel(
            channel((p) => p.getR() & 255),
            channel((p) => p.getG() & 255),
            channel((p) => p.getB() & 255),
            channel((p) => p.getA() & 255),
        );
    }

    /**
    An image as a face of the cube maps of the graphics cards (OpenGL, Vulkan
    and Direct3D), which are seen from outside of the cube: the four images
    around are turned half around, and those of up and down stay as they are.
    The axes of those cube maps are the ones of OpenGL, with y up: the programs
    look for the direction (x, z, -y), and the faces +X, -X, +Y, -Y, +Z and -Z
    are `RIGHT`, `LEFT`, `UP`, `DOWN`, `BACK` and `FRONT`.
    @param side `FRONT`, `RIGHT`...
    */
    /// OWN (return): new object, or null if the image is missing; the caller holds it.
    public createCubeMapFace(side: number): RGBAImageUncompressed | null {
        const image = this.imagesRef[side];
        if (!image) return null;
        if (side === CubeMapBackground.UP || side === CubeMapBackground.DOWN) return image.clone();
        return ImageOperations.flipVertically(ImageOperations.flipHorizontally(image));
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
