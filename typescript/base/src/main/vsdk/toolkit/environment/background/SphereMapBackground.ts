import { Vector3Df } from "../../mathCore/linealAlgebra/Vector3Df.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { RGBAImageUncompressed } from "../../media/image/RGBAImageUncompressed.js";
import { Ray } from "../geometry/element/Ray.js";
import { RayHit } from "../geometry/element/RayHit.js";
import { Sphere } from "../geometry/volume/Sphere.js";
import { CubeMapBackground } from "./CubeMapBackground.js";
import { Camera } from "../camera/Camera.js";
import { Background } from "./Background.js";

/**
Background defined by a sphere map: one image of a mirror ball, seen from far
away by somebody who looks to the front (+y), with +x at the right and +z up.
It has every direction: the middle of the ball shows the back (-y), and its
border the front, where the image has few pixels and so the background is
blurred. It is the image of the `GL_SPHERE_MAP` texture coordinates of
OpenGL. Image and camera are referenced, not owned.
*/
export class SphereMapBackground extends Background {
    /** Pixels at the border of the ball that are not used, as they are mixed with what is out of it. */
    private static readonly BORDER_PIXELS = 1.5;

    /// OWN: part of this object; released with it
    private readonly boundingSphere = new Sphere(1);

    /// BORROW: `cameraRef`: camera of the caller; must outlive this background
    /// BORROW: `imageRef`: image of the caller, usually in `SimpleScene.addImage`; must outlive this background
    public constructor(
        private cameraRef: Camera,
        private imageRef: RGBAImageUncompressed,
    ) {
        super();
    }

    /// BORROW (return): attribute `imageRef`
    public getImage(): RGBAImageUncompressed {
        return this.imageRef;
    }

    /// BORROW: `image`: kept in attribute `imageRef`
    public setImage(image: RGBAImageUncompressed): void {
        this.imageRef = image;
    }

    /// BORROW (return): attribute `cameraRef`
    public getCamera(): Camera {
        return this.cameraRef;
    }

    /// BORROW: `camera`: kept in attribute `cameraRef`
    public setCamera(camera: Camera): void {
        this.cameraRef = camera;
    }

    /**
    The ray from the center of a sphere around the scene hits it at a point,
    whose texture coordinates are those of the pixel of the ball that reflects
    that point.
    @param d viewing direction
    @return color as viewed in given direction; black without an image or a
    direction
    */
    public override colorInDireccion(d: Vector3Dd): ColorRgb {
        const ray = new Ray(new Vector3Dd(), d.normalized());
        const hit = new RayHit();
        if (!this.imageRef || !this.boundingSphere.doIntersectionFirstHit(ray, hit)) return new ColorRgb();
        const width = this.imageRef.getXSize(),
            height = this.imageRef.getYSize();
        if (width <= 0 || height <= 0) return new ColorRgb();
        // The normal of the ball that reflects the point to the eye, which is towards -y,
        // is halfway between both: (x, z)/sqrt(2*(1 - y)), at sqrt((1 + y)/2) from the middle
        const point = hit.getPoint();
        const x = point.x(),
            y = point.y(),
            z = point.z();
        const side = Math.sqrt(x * x + z * z);
        const distance = y > 0 ? Math.sqrt(0.5 * (1 + y)) : side / Math.sqrt(2 * (1 - y));
        // The interpolation does not reach the pixels out of the ball
        const radius = Math.min(
            distance,
            Math.max(0, 1 - (2 * SphereMapBackground.BORDER_PIXELS) / Math.min(width, height)),
        );
        // At the front, which is all the border of the ball, any place of it
        const right = side > 0 ? (radius * x) / side : 0;
        const up = side > 0 ? (radius * z) / side : y > 0 ? radius : 0;
        // Sampling gives the pixels themselves at their corners, not at their centers
        return this.imageRef.getColorRgbBiLinear(0.5 * (1 + right) - 0.5 / width, 0.5 * (1 - up) - 0.5 / height);
    }

    /**
    The ball that reflects the surroundings of a cube map.
    @param size width and height of the image
    @return the ball, which touches the borders of the image, over black
    */
    /// BORROW: `surroundings`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static createImage(surroundings: CubeMapBackground, size: number): RGBAImageUncompressed {
        const image = new RGBAImageUncompressed();
        image.initNoFill(size, size);
        const f = Math.fround;
        const half = f(size / 2);
        // As the programs of NVIDIA for the first cube maps do it: a quarter of a pixel, not half
        const offset = f(0.25 / half);
        const coordinate = (i: number) => f(f(f(i / half) - 1) + offset);
        for (let j = 0; j < size; j++) {
            const row = size - 1 - j,
                z = coordinate(j);
            for (let i = 0; i < size; i++) {
                const x = coordinate(i);
                const squaredY = f(f(1 - f(x * x)) - f(z * z));
                if (squaredY < 0) {
                    image.putPixel(i, row, 0, 0, 0, 255);
                    continue;
                }
                const y = f(Math.sqrt(squaredY));
                const direction = new Vector3Df(f(x * 2 * y), -f(f(y * 2 * y) - 1), f(z * 2 * y));
                image.putPixel(i, row, surroundings.sampleInsideImage(direction));
            }
        }
        return image;
    }
}
