import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import type { Image } from "@vitral/base/vsdk/toolkit/media/Image";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/RGBImageUncompressed";
import { File } from "../../../../java/io/File.js";
import { ImagePersistence } from "../image/ImagePersistence.js";
import { _ImportedBody } from "@vitral/base/vsdk/toolkit/io/geometry/_ImportedBody";
import { _Reader3dsChunk } from "./_Reader3dsChunk.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsMaterialLibrary`: the materials
of a 3DS file, read from its `_Reader3dsChunk.ID_MATERIAL` chunks, and the
images of their texture maps, which are loaded from the folder of the file
the first time a mesh uses them.
*/
export class _Reader3dsMaterialLibrary {
    private readonly materials: SimpleMaterial[] = [];
    private readonly textureFilenames: (string | null)[] = [];
    private readonly images = new Map<string, Image>();
    private bumpMapReported = false;
    private secondTextureReported = false;

    public constructor(private readonly folder: string) {}

    public read(materialChunk: _Reader3dsChunk): void {
        let material = new SimpleMaterial().withDoubleSided(false);
        let textureFilename: string | null = null;

        while (materialChunk.hasSubChunk()) {
            const chunk = materialChunk.nextSubChunk();
            switch (chunk.id) {
                case _Reader3dsChunk.ID_MATERIAL_NAME:
                    material = material.withName(chunk.readString());
                    break;
                case _Reader3dsChunk.ID_MATERIAL_AMBIENT:
                    material = material.withAmbient(_Reader3dsMaterialLibrary.readColor(chunk));
                    break;
                case _Reader3dsChunk.ID_MATERIAL_DIFFUSE:
                    material = material.withDiffuse(_Reader3dsMaterialLibrary.readColor(chunk));
                    break;
                case _Reader3dsChunk.ID_MATERIAL_SPECULAR:
                    material = material.withSpecular(_Reader3dsMaterialLibrary.readColor(chunk));
                    break;
                case _Reader3dsChunk.ID_MATERIAL_SHININESS:
                    material = material.withPhongExponent(_Reader3dsMaterialLibrary.readPercentage(chunk));
                    break;
                case _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY: {
                    const transparency = Math.min(_Reader3dsMaterialLibrary.readPercentage(chunk), 100);
                    if (transparency > 0) {
                        material = material.withOpacity(1.0 - transparency / 100.0);
                    }
                    break;
                }
                case _Reader3dsChunk.ID_MATERIAL_TWO_SIDED:
                    material = material.withDoubleSided(true);
                    break;
                case _Reader3dsChunk.ID_MATERIAL_TEXTURE1:
                    textureFilename = _Reader3dsMaterialLibrary.readMapFilename(chunk);
                    break;
                case _Reader3dsChunk.ID_MATERIAL_BUMP_MAP:
                    this.bumpMapReported = this.reportOnce(this.bumpMapReported, "bump maps");
                    break;
                case _Reader3dsChunk.ID_MATERIAL_TEXTURE2:
                    this.secondTextureReported = this.reportOnce(this.secondTextureReported, "second texture maps");
                    break;
                default:
                    break;
            }
        }
        this.materials.push(material);
        this.textureFilenames.push(textureFilename);
    }

    /** The material with the name, or the default material. */
    public material(name: string): SimpleMaterial {
        const index = this.indexOf(name);

        return index >= 0 ? this.materials[index]! : _ImportedBody.defaultMaterial(true);
    }

    /** The texture image of the material with the name, or null. */
    public texture(name: string): Image | null {
        const index = this.indexOf(name);

        if (index < 0) {
            return null;
        }
        const filename = this.textureFilenames[index];
        if (filename === null || filename === undefined || filename.length === 0) {
            return null;
        }
        let image = this.images.get(filename);
        if (image === undefined) {
            image = this.loadImage(filename);
            this.images.set(filename, image);
        }
        return image;
    }

    private indexOf(name: string): number {
        for (let i = 0; i < this.materials.length; i++) {
            if (name === this.materials[i]!.getName()) {
                return i;
            }
        }
        return -1;
    }

    /**
    Texture maps of 3DS files name their images in upper case, as DOS did;
    the images are looked for in lower case. An image that cannot be read is
    replaced by a test pattern.
    */
    private loadImage(filename: string): Image {
        const path = this.folder + "/" + filename.toLowerCase();

        try {
            return ImagePersistence.importRGB<RGBImageUncompressed>(new File(path));
        } catch (e) {
            Logger.reportMessage(
                this,
                VSDK.WARNING,
                "Reader3ds.loadImage",
                'Cannot read the image "' + path + '", using a test pattern: ' + String(e),
            );
            const pattern = new RGBImageUncompressed();
            pattern.init(64, 64);
            pattern.createTestPattern();
            return pattern;
        }
    }

    private reportOnce(reported: boolean, feature: string): boolean {
        if (!reported) {
            Logger.reportMessage(
                this,
                VSDK.WARNING,
                "Reader3ds.read",
                "The " + feature + " of the materials are not imported.",
            );
        }
        return true;
    }

    /** Color of a color chunk: black when it has no color sub-chunk. */
    private static readColor(colorChunk: _Reader3dsChunk): ColorRgb {
        let color = new ColorRgb();

        while (colorChunk.hasSubChunk()) {
            const chunk = colorChunk.nextSubChunk();
            if (chunk.id === _Reader3dsChunk.ID_COLOR_BYTES) {
                const r = chunk.readByte() / 255.0;
                const g = chunk.readByte() / 255.0;
                const b = chunk.readByte() / 255.0;
                color = new ColorRgb(r, g, b);
            } else if (chunk.id === _Reader3dsChunk.ID_COLOR_FLOAT) {
                const r = chunk.readFloat();
                const g = chunk.readFloat();
                const b = chunk.readFloat();
                color = new ColorRgb(r, g, b);
            }
        }
        return color;
    }

    /** Percentage of a chunk: 0 when it has no percentage sub-chunk. */
    private static readPercentage(percentageChunk: _Reader3dsChunk): number {
        let percentage = 0;

        while (percentageChunk.hasSubChunk()) {
            const chunk = percentageChunk.nextSubChunk();
            if (chunk.id === _Reader3dsChunk.ID_PERCENTAGE) {
                percentage = chunk.readWord();
            }
        }
        return percentage;
    }

    private static readMapFilename(mapChunk: _Reader3dsChunk): string | null {
        let filename: string | null = null;

        while (mapChunk.hasSubChunk()) {
            const chunk = mapChunk.nextSubChunk();
            if (chunk.id === _Reader3dsChunk.ID_MATERIAL_MAP_FILENAME) {
                filename = chunk.readString();
            }
        }
        return filename;
    }
}
