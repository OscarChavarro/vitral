import { VSDK } from "../../../common/VSDK.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Logger } from "../../../common/logging/Logger.js";
import { SimpleMaterial } from "../../../environment/material/SimpleMaterial.js";
import type { Image } from "../../../media/image/Image.js";
import { _ImportedBody } from "../_ImportedBody.js";
import { _Reader3dsChunk } from "./_Reader3dsChunk.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsMaterialLibrary`: the materials
of a 3DS file, read from its `_Reader3dsChunk.ID_MATERIAL` chunks, and the
images of their texture maps, which are asked for the first time a mesh uses
them.

Java's `folderImages`, which reads the images from the folder of the file,
is in `@vitral/fs` (`Reader3ds.folderImages`): base has no file system.
*/
export class _Reader3dsMaterialLibrary {
    private static readonly SIMPLE_MATERIAL = "vsdk.toolkit.environment.material.SimpleMaterial";
    private static readonly COLOR = "vsdk.toolkit.common.color.ColorRgb";
    private static readonly INTEGER = "java.lang.Integer";
    private static readonly STRING = "java.lang.String";
    private static readonly IMAGE = "vsdk.toolkit.media.image.Image";

    /// OWN: elements are part of this object; released with it
    private readonly materials: SimpleMaterial[] = [];
    private readonly textureFilenames: (string | null)[] = [];
    /// BORROW: elements owned by the scene that received them with `addImage`; null for an image not found
    private readonly images = new Map<string, Image | null>();
    private bumpMapReported = false;
    private secondTextureReported = false;

    /**
    @param textureImages gives the image of a texture map from the name of
    its file; null for no textures
    */
    public constructor(private readonly textureImages: ((filename: string) => Image | null) | null) {}

    public read(materialChunk: _Reader3dsChunk): void {
        let material = new SimpleMaterial().withDoubleSided(false);
        let textureFilename: string | null = null;
        const self = _Reader3dsMaterialLibrary;

        _Reader3dsChunk.labeled(materialChunk.getData(), self.SIMPLE_MATERIAL, "material", () =>
            materialChunk.readSubChunks((chunk) => {
                switch (chunk.getId()) {
                    case _Reader3dsChunk.ID_MATERIAL_NAME:
                        material = material.withName(self.readName(chunk));
                        break;
                    case _Reader3dsChunk.ID_MATERIAL_AMBIENT:
                        material = material.withAmbient(self.readColor(chunk, "ambient"));
                        break;
                    case _Reader3dsChunk.ID_MATERIAL_DIFFUSE:
                        material = material.withDiffuse(self.readColor(chunk, "diffuse"));
                        break;
                    case _Reader3dsChunk.ID_MATERIAL_SPECULAR:
                        material = material.withSpecular(self.readColor(chunk, "specular"));
                        break;
                    case _Reader3dsChunk.ID_MATERIAL_SHININESS:
                        material = material.withPhongExponent(self.readPercentage(chunk, "shininess"));
                        break;
                    case _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY: {
                        const transparency = Math.min(self.readPercentage(chunk, "transparency"), 100);
                        if (transparency > 0) {
                            material = material.withOpacity(1.0 - transparency / 100.0);
                        }
                        break;
                    }
                    case _Reader3dsChunk.ID_MATERIAL_TWO_SIDED:
                        material = material.withDoubleSided(true);
                        break;
                    case _Reader3dsChunk.ID_MATERIAL_TEXTURE1:
                        textureFilename = self.readMapFilename(chunk);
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
            }),
        );
        this.materials.push(material);
        this.textureFilenames.push(textureFilename);
    }

    /** The material with the name, or the default material. */
    /// OWN (return): new object; the caller owns it
    public material(name: string): SimpleMaterial {
        const index = this.indexOf(name);

        return index >= 0 ? this.materials[index]! : _ImportedBody.defaultMaterial(true);
    }

    /** The texture image of the material with the name, or null. */
    /// BORROW (return): image owned by the scene, or null
    public texture(name: string): Image | null {
        const index = this.indexOf(name);

        if (index < 0 || this.textureImages === null) {
            return null;
        }
        const filename = this.textureFilenames[index];
        if (filename === null || filename === undefined || filename.length === 0) {
            return null;
        }
        if (!this.images.has(filename)) {
            this.images.set(filename, this.textureImages(filename));
        }
        return this.images.get(filename) ?? null;
    }

    private indexOf(name: string): number {
        for (let i = 0; i < this.materials.length; i++) {
            if (name === this.materials[i]!.getName()) {
                return i;
            }
        }
        return -1;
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

    private static readName(chunk: _Reader3dsChunk): string {
        return _Reader3dsChunk.labeled(chunk.getData(), _Reader3dsMaterialLibrary.STRING, "name", () =>
            chunk.getData().readAsciiString(),
        );
    }

    /** Color of a color chunk: black when it has no color sub-chunk. */
    private static readColor(colorChunk: _Reader3dsChunk, role: string): ColorRgb {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this function
        const dataRef = colorChunk.getData();
        const type = _Reader3dsMaterialLibrary.COLOR;
        let color = new ColorRgb();

        _Reader3dsChunk.labeled(dataRef, type, role, () =>
            colorChunk.readSubChunks((chunk) => {
                if (chunk.getId() === _Reader3dsChunk.ID_COLOR_BYTES) {
                    color = _Reader3dsChunk.labeled(dataRef, type, "color", () => {
                        const r = dataRef.readUInt8() / 255.0;
                        const g = dataRef.readUInt8() / 255.0;
                        const b = dataRef.readUInt8() / 255.0;
                        return new ColorRgb(r, g, b);
                    });
                } else if (chunk.getId() === _Reader3dsChunk.ID_COLOR_FLOAT) {
                    color = _Reader3dsChunk.labeled(dataRef, type, "color", () => {
                        const r = dataRef.readFloat32LE();
                        const g = dataRef.readFloat32LE();
                        const b = dataRef.readFloat32LE();
                        return new ColorRgb(r, g, b);
                    });
                }
            }),
        );
        return color;
    }

    /** Percentage of a chunk: 0 when it has no percentage sub-chunk. */
    private static readPercentage(percentageChunk: _Reader3dsChunk, role: string): number {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this function
        const dataRef = percentageChunk.getData();
        const type = _Reader3dsMaterialLibrary.INTEGER;
        let percentage = 0;

        _Reader3dsChunk.labeled(dataRef, type, role, () =>
            percentageChunk.readSubChunks((chunk) => {
                if (chunk.getId() === _Reader3dsChunk.ID_PERCENTAGE) {
                    percentage = _Reader3dsChunk.labeled(dataRef, type, "percentage", () => dataRef.readUInt16LE());
                }
            }),
        );
        return percentage;
    }

    private static readMapFilename(mapChunk: _Reader3dsChunk): string | null {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this function
        const dataRef = mapChunk.getData();
        let filename: string | null = null;

        _Reader3dsChunk.labeled(dataRef, _Reader3dsMaterialLibrary.IMAGE, "textureMap", () =>
            mapChunk.readSubChunks((chunk) => {
                if (chunk.getId() === _Reader3dsChunk.ID_MATERIAL_MAP_FILENAME) {
                    filename = _Reader3dsChunk.labeled(dataRef, _Reader3dsMaterialLibrary.STRING, "filename", () =>
                        dataRef.readAsciiString(),
                    );
                }
            }),
        );
        return filename;
    }
}
