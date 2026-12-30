import { ColorRgba } from "../../../common/color/ColorRgba.js";
import type { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { IndexedColorImageHDRUncompressed } from "../../image/IndexedColorImageHDRUncompressed.js";
import { RGBAPixelHDR } from "../../image/RGBAPixelHDR.js";
import type { ControlledRGBAImageHDRUncompressed } from "./ControlledRGBAImageHDRUncompressed.js";
import { ImageToSolidTextureInterpolationTypes } from "./ImageToSolidTextureInterpolationTypes.js";
import { SolidTextureCoordinate, SolidTextureCoordinateMapper } from "./SolidTextureCoordinateMapper.js";

/**
Java's `int[] index` out parameter, which every sampling entry point below
writes the palette index into alongside the color it accumulates. A holder
object is the TypeScript spelling; see {@link SolidTextureCoordinate}.
*/
class _MaterialIndex {
    private value = 0;

    public getValue(): number {
        return this.value;
    }

    public setValue(value: number): void {
        this.value = value;
    }
}

/**
Port of `vsdk.toolkit.media.solidTexture.from2d.ImageTexture`.

Samples a 2D image as if it were a solid texture: {@link imageMap} takes the
color, {@link materialMap} takes the palette index as a material number, and
{@link bumpMap} takes three neighboring samples and builds a perturbed normal
from their luminance.

As in {@link ColorTextureFixture}, every sampler *adds* into the color it is
given rather than assigning it.
*/
export class ImageTexture {
    private static readonly MAX_PTS = 4;

    /// BORROW: `imageRef`: valid during the call
    public imageMap(
        x: number,
        y: number,
        z: number,
        imageRef: ControlledRGBAImageHDRUncompressed,
        color: ColorRgba,
        smallTolerance: number,
    ): void {
        const mapper = new SolidTextureCoordinateMapper();
        /// OWN: released at the end of this function
        const coordinate = new SolidTextureCoordinate();
        const regNumber = new _MaterialIndex();
        if (mapper.map(x, y, z, imageRef, coordinate, smallTolerance)) {
            color.setR(1.0);
            color.setG(1.0);
            color.setB(1.0);
            color.setA(1.0);
            return;
        }
        ImageTexture.imageColorAt(imageRef, coordinate.getX(), coordinate.getY(), color, regNumber);
    }

    /// BORROW: `materialImageRef`: valid during the call
    public materialMap(
        intersectionPoint: Vector3Dd,
        textureTransformationInverse: Matrix4x4d | null,
        materialImageRef: ControlledRGBAImageHDRUncompressed,
        numberOfMaterials: number,
        smallTolerance: number,
    ): number {
        let transformedPoint: Vector3Dd;
        if (textureTransformationInverse !== null) {
            transformedPoint = textureTransformationInverse.transpose().multiply(intersectionPoint);
        } else {
            transformedPoint = intersectionPoint;
        }

        const mapper = new SolidTextureCoordinateMapper();
        /// OWN: released at the end of this function
        const coordinate = new SolidTextureCoordinate();
        const regNumber = new _MaterialIndex();
        let materialNumber: number;
        if (
            mapper.map(
                transformedPoint.x(),
                transformedPoint.y(),
                transformedPoint.z(),
                materialImageRef,
                coordinate,
                smallTolerance,
            )
        ) {
            materialNumber = 0;
        } else {
            const color = new ColorRgba();
            ImageTexture.imageColorAt(materialImageRef, coordinate.getX(), coordinate.getY(), color, regNumber);
            if (materialImageRef.getIndexedData() === null) {
                materialNumber = Math.trunc(color.getR() * 255.0 + 0.5);
            } else {
                materialNumber = regNumber.getValue();
            }
        }
        if (numberOfMaterials > 0 && materialNumber >= numberOfMaterials) {
            materialNumber %= numberOfMaterials;
        }
        if (materialNumber < numberOfMaterials) {
            return materialNumber;
        }
        return -1;
    }

    /// BORROW: `bumpImageRef`: valid during the call
    public bumpMap(
        x: number,
        y: number,
        z: number,
        bumpImageRef: ControlledRGBAImageHDRUncompressed,
        bumpAmount: number,
        normal: Vector3Dd,
        smallTolerance: number,
    ): Vector3Dd {
        const mapper = new SolidTextureCoordinateMapper();
        /// OWN: released at the end of this function
        const coordinate = new SolidTextureCoordinate();
        if (mapper.map(x, y, z, bumpImageRef, coordinate, smallTolerance)) {
            return normal;
        }

        const index = new _MaterialIndex();
        const index2 = new _MaterialIndex();
        const index3 = new _MaterialIndex();
        const color = new ColorRgba();
        const color2 = new ColorRgba();
        const color3 = new ColorRgba();
        ImageTexture.imageColorAt(bumpImageRef, coordinate.getX(), coordinate.getY(), color, index);

        coordinate.setX(coordinate.getX() - 1);
        coordinate.setY(coordinate.getY() + 1);
        ImageTexture.wrap(bumpImageRef, coordinate);
        ImageTexture.imageColorAt(bumpImageRef, coordinate.getX(), coordinate.getY(), color2, index2);

        coordinate.setX(coordinate.getX() + 2.0);
        ImageTexture.wrap(bumpImageRef, coordinate);
        ImageTexture.imageColorAt(bumpImageRef, coordinate.getX(), coordinate.getY(), color3, index3);

        let p1: Vector3Dd;
        let p2: Vector3Dd;
        let p3: Vector3Dd;
        if (bumpImageRef.getIndexedData() === null || bumpImageRef.getUseColorFlag()) {
            p1 = new Vector3Dd(0.0, bumpAmount * ImageTexture.luminance(color), 0.0);
            p2 = new Vector3Dd(0.0, bumpAmount * ImageTexture.luminance(color2), 1.0);
            p3 = new Vector3Dd(1.0, bumpAmount * ImageTexture.luminance(color3), 1.0);
        } else {
            p1 = new Vector3Dd(0.0, bumpAmount * index.getValue(), 0.0);
            p2 = new Vector3Dd(0.0, bumpAmount * index2.getValue(), 1.0);
            p3 = new Vector3Dd(1.0, bumpAmount * index3.getValue(), 1.0);
        }

        let xPrime: Vector3Dd = p1.subtract(p2);
        let yPrime: Vector3Dd = p3.subtract(p2);
        const bumpNormal: Vector3Dd = yPrime.crossProduct(xPrime).normalized();

        yPrime = new Vector3Dd(normal.x(), normal.y(), normal.z());
        const temp = new Vector3Dd(0.0, 1.0, 0.0);
        xPrime = yPrime.crossProduct(temp);
        let length: number = xPrime.length();
        if (length < 1.0e-9) {
            if (Math.abs(normal.y() - 1.0) < smallTolerance) {
                yPrime = new Vector3Dd(0.0, 1.0, 0.0);
            } else {
                yPrime = new Vector3Dd(0.0, -1.0, 0.0);
            }
            xPrime = new Vector3Dd(1.0, 0.0, 0.0);
            length = 1.0;
        }
        xPrime = xPrime.multiply(1.0 / length);
        let zPrime: Vector3Dd = xPrime.crossProduct(yPrime).normalized();
        xPrime = xPrime.multiply(bumpNormal.x());
        yPrime = yPrime.multiply(bumpNormal.y());
        zPrime = zPrime.multiply(bumpNormal.z());
        return xPrime.add(yPrime).add(zPrime).normalized();
    }

    /// BORROW: `imageRef`, `indexRef`: valid during the call
    private static imageColorAt(
        imageRef: ControlledRGBAImageHDRUncompressed,
        xCoordinate: number,
        yCoordinate: number,
        color: ColorRgba,
        indexRef: _MaterialIndex,
    ): void {
        if (imageRef.getInterpolationTypeEnum() === ImageToSolidTextureInterpolationTypes.NO_INTERPOLATION) {
            ImageTexture.noInterpolation(imageRef, xCoordinate, yCoordinate, color, indexRef);
        } else {
            ImageTexture.interp(imageRef, xCoordinate, yCoordinate, color, indexRef);
        }
    }

    /// BORROW: `imageRef`, `indexRef`: valid during the call
    private static noInterpolation(
        imageRef: ControlledRGBAImageHDRUncompressed,
        xCoordinate: number,
        yCoordinate: number,
        color: ColorRgba,
        indexRef: _MaterialIndex,
    ): void {
        /// OWN: released at the end of this function
        const wrapped = new SolidTextureCoordinate(xCoordinate, yCoordinate);
        ImageTexture.wrap(imageRef, wrapped);
        const x: number = Math.trunc(wrapped.getX());
        const y: number = Math.trunc(wrapped.getY());

        /// BORROW: result of `ControlledRGBAImageHDRUncompressed.getIndexedData`; valid in this function
        const indexedDataRef: IndexedColorImageHDRUncompressed | null = imageRef.getIndexedData();
        if (indexedDataRef === null) {
            const pixel = new RGBAPixelHDR();
            imageRef.getPixel(x, y, pixel);
            color.setR(color.getR() + pixel.getR() / 255.0);
            color.setG(color.getG() + pixel.getG() / 255.0);
            color.setB(color.getB() + pixel.getB() / 255.0);
            indexRef.setValue(-1);
        } else {
            indexRef.setValue(indexedDataRef.getPixel(x, y));
            /// BORROW: element of `indexedDataRef.getColorTable()`; valid in this function
            const mapColorRef: RGBAPixelHDR = indexedDataRef.getColorTable()![indexRef.getValue()]!;
            color.setR(color.getR() + mapColorRef.getR() / 255.0);
            color.setG(color.getG() + mapColorRef.getG() / 255.0);
            color.setB(color.getB() + mapColorRef.getB() / 255.0);
            color.setA(color.getA() + mapColorRef.getA() / 255.0);
        }
    }

    /// BORROW: `imageRef`, `indexRef`: valid during the call
    private static interp(
        imageRef: ControlledRGBAImageHDRUncompressed,
        xCoordinate: number,
        yCoordinate: number,
        color: ColorRgba,
        indexRef: _MaterialIndex,
    ): void {
        const cornersIndex = new Array<number>(4).fill(0);
        const indexCrn = new Array<number>(4).fill(0);
        const cornerColor: ColorRgba[] = [new ColorRgba(), new ColorRgba(), new ColorRgba(), new ColorRgba()];
        const redCrn = new Array<number>(4).fill(0);
        const greenCrn = new Array<number>(4).fill(0);
        const blueCrn = new Array<number>(4).fill(0);
        const alphaCrn = new Array<number>(4).fill(0);
        let val1 = 0.0;
        let val2 = 0.0;
        let val3 = 0.0;
        let val4 = 0.0;
        const x: number = Math.trunc(xCoordinate);
        const y: number = Math.trunc(yCoordinate);

        if (imageRef.getInterpolationTypeEnum() === ImageToSolidTextureInterpolationTypes.BI_LINEAR) {
            cornersIndex[0] = ImageTexture.noInterpolationAt(imageRef, x + 1.0, y, cornerColor[0]!);
            cornersIndex[1] = ImageTexture.noInterpolationAt(imageRef, x, y, cornerColor[1]!);
            cornersIndex[2] = ImageTexture.noInterpolationAt(imageRef, x + 1.0, y - 1.0, cornerColor[2]!);
            cornersIndex[3] = ImageTexture.noInterpolationAt(imageRef, x, y - 1.0, cornerColor[3]!);
            ImageTexture.fillChannels(cornerColor, redCrn, greenCrn, blueCrn, alphaCrn);
            val1 = ImageTexture.biLinear(redCrn, xCoordinate, yCoordinate);
            val2 = ImageTexture.biLinear(greenCrn, xCoordinate, yCoordinate);
            val3 = ImageTexture.biLinear(blueCrn, xCoordinate, yCoordinate);
            val4 = ImageTexture.biLinear(alphaCrn, xCoordinate, yCoordinate);
        }
        if (imageRef.getInterpolationTypeEnum() === ImageToSolidTextureInterpolationTypes.NORMALIZED_DIST) {
            cornersIndex[0] = ImageTexture.noInterpolationAt(imageRef, x, y - 1.0, cornerColor[0]!);
            cornersIndex[1] = ImageTexture.noInterpolationAt(imageRef, x + 1.0, y - 1.0, cornerColor[1]!);
            cornersIndex[2] = ImageTexture.noInterpolationAt(imageRef, x, y, cornerColor[2]!);
            cornersIndex[3] = ImageTexture.noInterpolationAt(imageRef, x + 1.0, y, cornerColor[3]!);
            ImageTexture.fillChannels(cornerColor, redCrn, greenCrn, blueCrn, alphaCrn);
            val1 = ImageTexture.normDist(redCrn, xCoordinate, yCoordinate);
            val2 = ImageTexture.normDist(greenCrn, xCoordinate, yCoordinate);
            val3 = ImageTexture.normDist(blueCrn, xCoordinate, yCoordinate);
            val4 = ImageTexture.normDist(alphaCrn, xCoordinate, yCoordinate);
        }

        if (
            imageRef.getInterpolationTypeEnum() === ImageToSolidTextureInterpolationTypes.NEAREST_NEIGHBOR ||
            imageRef.getInterpolationTypeEnum() === ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE
        ) {
            // The pixel (i, j) is at the position (i, j + 1), as in the other cases
            let value = new ColorRgba();
            indexRef.setValue(
                ImageTexture.noInterpolationAt(
                    imageRef,
                    Math.floor(xCoordinate + 0.5),
                    Math.floor(yCoordinate + 0.5) - 1.0,
                    value,
                ),
            );
            if (imageRef.getInterpolationTypeEnum() === ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE) {
                value = ImageTexture.cubicSpline(imageRef, xCoordinate, yCoordinate);
            }
            val1 = value.getR();
            val2 = value.getG();
            val3 = value.getB();
            val4 = value.getA();
        }

        color.setR(color.getR() + val1);
        color.setG(color.getG() + val2);
        color.setB(color.getB() + val3);
        color.setA(color.getA() + val4);
        for (let i = 0; i < 4; i++) {
            indexCrn[i] = cornersIndex[i]!;
        }
        if (imageRef.getInterpolationTypeEnum() === ImageToSolidTextureInterpolationTypes.BI_LINEAR) {
            indexRef.setValue(Math.trunc(ImageTexture.biLinear(indexCrn, xCoordinate, yCoordinate) + 0.5));
        }
        if (imageRef.getInterpolationTypeEnum() === ImageToSolidTextureInterpolationTypes.NORMALIZED_DIST) {
            indexRef.setValue(Math.trunc(ImageTexture.normDist(indexCrn, xCoordinate, yCoordinate) + 0.5));
        }
    }

    /**
    Catmull-Rom spline over the 4x4 pixels around the given position.
    */
    /// BORROW: `imageRef`: valid during the call
    private static cubicSpline(
        imageRef: ControlledRGBAImageHDRUncompressed,
        xCoordinate: number,
        yCoordinate: number,
    ): ColorRgba {
        const x: number = Math.trunc(xCoordinate);
        const y: number = Math.trunc(yCoordinate);
        const xWeights: number[] = ImageTexture.cubicWeights(xCoordinate - x);
        const yWeights: number[] = ImageTexture.cubicWeights(yCoordinate - y);
        let r = 0.0;
        let g = 0.0;
        let b = 0.0;
        let a = 0.0;
        for (let j = 0; j < ImageTexture.MAX_PTS; j++) {
            for (let i = 0; i < ImageTexture.MAX_PTS; i++) {
                const pixelColor = new ColorRgba();
                const weight: number = xWeights[i]! * yWeights[j]!;
                ImageTexture.noInterpolationAt(imageRef, x + i - 1.0, y + j - 2.0, pixelColor);
                r += weight * pixelColor.getR();
                g += weight * pixelColor.getG();
                b += weight * pixelColor.getB();
                a += weight * pixelColor.getA();
            }
        }
        // The spline can go out of the range of the pixels
        const value = new ColorRgba();
        value.setR(ImageTexture.clampToUnit(r));
        value.setG(ImageTexture.clampToUnit(g));
        value.setB(ImageTexture.clampToUnit(b));
        value.setA(ImageTexture.clampToUnit(a));
        return value;
    }

    private static cubicWeights(t: number): number[] {
        const t2: number = t * t;
        const t3: number = t2 * t;
        return [
            0.5 * (2.0 * t2 - t - t3),
            0.5 * (2.0 - 5.0 * t2 + 3.0 * t3),
            0.5 * (t + 4.0 * t2 - 3.0 * t3),
            0.5 * (t3 - t2),
        ];
    }

    private static clampToUnit(value: number): number {
        return Math.max(0.0, Math.min(1.0, value));
    }

    /// BORROW: `imageRef`: valid during the call
    private static noInterpolationAt(
        imageRef: ControlledRGBAImageHDRUncompressed,
        x: number,
        y: number,
        color: ColorRgba,
    ): number {
        /// OWN: released at the end of this function
        const index = new _MaterialIndex();
        ImageTexture.noInterpolation(imageRef, x, y, color, index);
        return index.getValue();
    }

    /// BORROW: `cornersRef`: valid during the call
    private static biLinear(cornersRef: readonly number[], x: number, y: number): number {
        const p: number = x - Math.trunc(x);
        const q: number = y - Math.trunc(y);
        return (
            p * q * cornersRef[0]! +
            q * (1.0 - p) * cornersRef[1]! +
            p * (1.0 - q) * cornersRef[2]! +
            (1.0 - p) * (1.0 - q) * cornersRef[3]!
        );
    }

    /// BORROW: `cornersRef`: valid during the call
    private static normDist(cornersRef: readonly number[], x: number, y: number): number {
        const p: number = x - Math.trunc(x);
        const q: number = y - Math.trunc(y);
        if (p === 0.0 && q === 0.0) {
            return cornersRef[0]!;
        }
        const wts = new Array<number>(ImageTexture.MAX_PTS).fill(0);
        wts[0] = ImageTexture.pythagoreanSq(p, q);
        wts[1] = ImageTexture.pythagoreanSq(1.0 - p, q);
        wts[2] = ImageTexture.pythagoreanSq(p, 1.0 - q);
        wts[3] = ImageTexture.pythagoreanSq(1.0 - p, 1.0 - q);
        let sumInvWts = 0.0;
        let sumI = 0.0;
        for (let i = 0; i < ImageTexture.MAX_PTS; i++) {
            sumInvWts += 1.0 / wts[i]!;
            sumI += cornersRef[i]! / wts[i]!;
        }
        return sumI / sumInvWts;
    }

    private static pythagoreanSq(a: number, b: number): number {
        return a * a + b * b;
    }

    private static fillChannels(
        cornerColor: readonly ColorRgba[],
        redCrn: number[],
        greenCrn: number[],
        blueCrn: number[],
        alphaCrn: number[],
    ): void {
        for (let i = 0; i < 4; i++) {
            redCrn[i] = cornerColor[i]!.getR();
            greenCrn[i] = cornerColor[i]!.getG();
            blueCrn[i] = cornerColor[i]!.getB();
            alphaCrn[i] = cornerColor[i]!.getA();
        }
    }

    private static luminance(color: ColorRgba): number {
        return 0.299 * color.getR() + 0.587 * color.getG() + 0.114 * color.getB();
    }

    /// BORROW: `imageRef`, `coordinateRef`: valid during the call
    private static wrap(imageRef: ControlledRGBAImageHDRUncompressed, coordinateRef: SolidTextureCoordinate): void {
        while (coordinateRef.getX() < 0.0) coordinateRef.setX(coordinateRef.getX() + imageRef.getXSize());
        while (coordinateRef.getX() >= imageRef.getXSize())
            coordinateRef.setX(coordinateRef.getX() - imageRef.getXSize());
        while (coordinateRef.getY() < 0.0) coordinateRef.setY(coordinateRef.getY() + imageRef.getYSize());
        while (coordinateRef.getY() >= imageRef.getYSize())
            coordinateRef.setY(coordinateRef.getY() - imageRef.getYSize());
    }
}
