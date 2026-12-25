import type { ControlledRGBAImageHDRUncompressed } from "./ControlledRGBAImageHDRUncompressed.js";
import { ImageToSolidTextureProjectionMethods } from "./ImageToSolidTextureProjectionMethods.js";

/**
The pair of image coordinates Java returns through two one-element `double[]`
out parameters. A mutable holder is the TypeScript spelling of that idiom, and
it keeps the read-modify-write sequences of the mapper and of
`ImageTexture.bumpMap` — which decrements and increments these very values
between samples — exactly as they are in Java.
*/
export class SolidTextureCoordinate {
    public constructor(
        private x = 0.0,
        private y = 0.0,
    ) {}

    public getX(): number {
        return this.x;
    }

    public setX(value: number): void {
        this.x = value;
    }

    public getY(): number {
        return this.y;
    }

    public setY(value: number): void {
        this.y = value;
    }
}

/**
Port of
`vsdk.toolkit.media.solidTexture.from2d.SolidTextureCoordinateMapper`.

Carries a point in solid-texture space onto an image, by one of the four
projections {@link ImageToSolidTextureProjectionMethods} names, and then wraps
the result into the image's own extent.

Note the return convention, which is Java's and is easy to read backwards:
{@link map} answers **true** when the point could not be mapped and the caller
should fall back, and **false** when the coordinates were written.
*/
export class SolidTextureCoordinateMapper {
    /// BORROW: `imageRef`, `coordinateRef`: valid during the call
    public map(
        x: number,
        y: number,
        z: number,
        imageRef: ControlledRGBAImageHDRUncompressed,
        coordinateRef: SolidTextureCoordinate,
        smallTolerance: number,
    ): boolean {
        let ok: boolean;
        switch (imageRef.getMapTypeEnum()) {
            case ImageToSolidTextureProjectionMethods.PLANAR_MAP:
                ok = SolidTextureCoordinateMapper.planarImageMap(x, y, z, imageRef, coordinateRef);
                break;
            case ImageToSolidTextureProjectionMethods.SPHERICAL_MAP:
                ok = SolidTextureCoordinateMapper.sphericalImageMap(x, y, z, imageRef, coordinateRef);
                break;
            case ImageToSolidTextureProjectionMethods.CYLINDRICAL_MAP:
                ok = SolidTextureCoordinateMapper.cylindricalImageMap(x, y, z, imageRef, coordinateRef);
                break;
            case ImageToSolidTextureProjectionMethods.TORUS_MAP:
                ok = SolidTextureCoordinateMapper.torusImageMap(x, y, z, imageRef, coordinateRef);
                break;
        }
        if (!ok) {
            return true;
        }

        coordinateRef.setY(coordinateRef.getY() + smallTolerance);
        coordinateRef.setX(coordinateRef.getX() + smallTolerance);
        coordinateRef.setY(imageRef.getYSize() - coordinateRef.getY());

        if (coordinateRef.getX() < 0.0) {
            coordinateRef.setX(coordinateRef.getX() + imageRef.getXSize());
        } else if (coordinateRef.getX() >= imageRef.getXSize()) {
            coordinateRef.setX(coordinateRef.getX() - imageRef.getXSize());
        }
        if (coordinateRef.getY() < 0.0) {
            coordinateRef.setY(coordinateRef.getY() + imageRef.getYSize());
        } else if (coordinateRef.getY() >= imageRef.getYSize()) {
            coordinateRef.setY(coordinateRef.getY() - imageRef.getYSize());
        }

        if (
            coordinateRef.getX() >= imageRef.getXSize() ||
            coordinateRef.getY() >= imageRef.getYSize() ||
            coordinateRef.getX() < 0.0 ||
            coordinateRef.getY() < 0.0
        ) {
            throw new Error("Picture index out of range");
        }
        return false;
    }

    /// BORROW: `imageRef`, `coordinateRef`: valid during the call
    private static cylindricalImageMap(
        x: number,
        y: number,
        z: number,
        imageRef: ControlledRGBAImageHDRUncompressed,
        coordinateRef: SolidTextureCoordinate,
    ): boolean {
        if (imageRef.getOnceFlag() && (y < 0.0 || y > 1.0)) {
            return false;
        }
        coordinateRef.setY((y * imageRef.getYSize()) % imageRef.getYSize());
        let len: number = Math.sqrt(x * x + y * y + z * z);
        if (len === 0.0) {
            return false;
        }
        x /= len;
        z /= len;

        len = Math.sqrt(x * x + z * z);
        if (len === 0.0) {
            return false;
        }
        let theta: number;
        if (z === 0.0) {
            theta = x > 0.0 ? 0.0 : Math.PI;
        } else {
            theta = Math.acos(x / len);
            if (z < 0.0) {
                theta = 2.0 * Math.PI - theta;
            }
        }
        theta /= 2.0 * Math.PI;
        coordinateRef.setX(theta * imageRef.getXSize());
        return true;
    }

    /// BORROW: `imageRef`, `coordinateRef`: valid during the call
    private static torusImageMap(
        x: number,
        y: number,
        z: number,
        imageRef: ControlledRGBAImageHDRUncompressed,
        coordinateRef: SolidTextureCoordinate,
    ): boolean {
        const r0: number = imageRef.getImageGradient().x();
        let len: number = Math.sqrt(x * x + z * z);
        if (len === 0.0) {
            return false;
        }
        let theta: number;
        if (z === 0.0) {
            theta = x > 0.0 ? 0.0 : Math.PI;
        } else {
            theta = Math.acos(x / len);
            if (z < 0.0) {
                theta = 2.0 * Math.PI - theta;
            }
        }
        theta = 0.0 - theta;

        x = len - r0;
        len = Math.sqrt(x * x + y * y);
        let phi: number = len === 0.0 ? 0.0 : Math.acos(-x / len);
        if (y > 0.0) {
            phi = 2.0 * Math.PI - phi;
        }
        theta /= 2.0 * Math.PI;
        phi /= 2.0 * Math.PI;
        coordinateRef.setX(-theta * imageRef.getXSize());
        coordinateRef.setY(phi * imageRef.getYSize());
        return true;
    }

    /// BORROW: `imageRef`, `coordinateRef`: valid during the call
    private static sphericalImageMap(
        x: number,
        y: number,
        z: number,
        imageRef: ControlledRGBAImageHDRUncompressed,
        coordinateRef: SolidTextureCoordinate,
    ): boolean {
        let len: number = Math.sqrt(x * x + y * y + z * z);
        if (len === 0.0) {
            return false;
        }
        x /= len;
        y /= len;
        z /= len;

        const phi: number = 0.5 + Math.asin(y) / Math.PI;
        len = Math.sqrt(x * x + z * z);
        let theta: number;
        if (len === 0.0) {
            theta = 0.0;
        } else if (z === 0.0) {
            theta = x > 0.0 ? 0.0 : Math.PI;
        } else {
            theta = Math.acos(x / len);
            if (z < 0.0) {
                theta = 2.0 * Math.PI - theta;
            }
        }
        theta /= 2.0 * Math.PI;
        coordinateRef.setX(theta * imageRef.getXSize());
        coordinateRef.setY(phi * imageRef.getYSize());
        return true;
    }

    /// BORROW: `imageRef`, `coordinateRef`: valid during the call
    private static planarImageMap(
        x: number,
        y: number,
        z: number,
        imageRef: ControlledRGBAImageHDRUncompressed,
        coordinateRef: SolidTextureCoordinate,
    ): boolean {
        if (imageRef.getImageGradient().x() !== 0.0) {
            if (imageRef.getOnceFlag() && (x < 0.0 || x > 1.0)) return false;
            if (imageRef.getImageGradient().x() > 0.0)
                coordinateRef.setX((x * imageRef.getXSize()) % imageRef.getXSize());
            else coordinateRef.setY((x * imageRef.getYSize()) % imageRef.getYSize());
        }
        if (imageRef.getImageGradient().y() !== 0.0) {
            if (imageRef.getOnceFlag() && (y < 0.0 || y > 1.0)) return false;
            if (imageRef.getImageGradient().y() > 0.0)
                coordinateRef.setX((y * imageRef.getXSize()) % imageRef.getXSize());
            else coordinateRef.setY((y * imageRef.getYSize()) % imageRef.getYSize());
        }
        if (imageRef.getImageGradient().z() !== 0.0) {
            if (imageRef.getOnceFlag() && (z < 0.0 || z > 1.0)) return false;
            if (imageRef.getImageGradient().z() > 0.0)
                coordinateRef.setX((z * imageRef.getXSize()) % imageRef.getXSize());
            else coordinateRef.setY((z * imageRef.getYSize()) % imageRef.getYSize());
        }
        return true;
    }
}
