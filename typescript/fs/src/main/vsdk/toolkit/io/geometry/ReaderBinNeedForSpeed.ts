import { BufferedInputStream } from "@vitral/base/java/io/BufferedInputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import type { ArrayList } from "@vitral/base/java/util/ArrayList";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { Image } from "@vitral/base/vsdk/toolkit/media/image/Image";
import { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageUncompressed";
import { RGBAPixel } from "@vitral/base/vsdk/toolkit/media/image/RGBAPixel";
import type { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { _ReaderBinNeedForSpeedPart } from "./_ReaderBinNeedForSpeedPart.js";
import { _ReaderBinNeedForSpeedStream } from "./_ReaderBinNeedForSpeedStream.js";

/**
Port of `vsdk.toolkit.io.geometry.ReaderBinNeedForSpeed`, the reader of the
car geometry files (.bin) of Need for Speed Underground, a format known only
in part.

The header gives the number of parts and two tables of identifiers. Each
part becomes a body (`_ReaderBinNeedForSpeedPart`). The textures of the
parts are images that `setTextures` gives by identifier; a texture that is
missing there becomes a 64x64 image of a color that `classifyTextureColor`
chooses.
*/
export class ReaderBinNeedForSpeed extends FilePersistenceElement {
    private static readonly MAGIC_FILE_START = 0x00134002;
    private static readonly MAGIC_PART_TABLE = 0x00134003;
    private static readonly MAGIC_SECOND_TABLE = 0x00134004;
    private static readonly MAGIC_PART = 0x00134011;
    private static readonly HEADER_SIZE = 128;
    private static readonly MISSING_TEXTURE_SIZE = 64;

    private static images: ArrayList<RGBAImageUncompressed> | null = null;
    private static ids: ArrayList<number> | null = null;

    /** Gives the textures of the next imports: an image for each identifier. The labels are not used. */
    public static setTextures(
        images: ArrayList<RGBAImageUncompressed> | null,
        ids: ArrayList<number> | null,
        _labels: ArrayList<string> | null,
    ): void {
        ReaderBinNeedForSpeed.images = images;
        ReaderBinNeedForSpeed.ids = ids;
    }

    /**
    Color for a missing texture: some known textures get green, blue, yellow
    (as the body of the Peugeot) or cyan, and the others white. Java's
    (byte)0xFF is stored as the unsigned pixel component.
    */
    public static classifyTextureColor(id: number): RGBAPixel {
        const p = new RGBAPixel();
        const max = 0xff;
        const min = 0x00;

        p.setR(max);
        p.setG(max);
        p.setB(max);
        p.setA(max);
        if (id === 0x5dd503ad) {
            p.setR(min);
            p.setB(min);
        } else if (id === 0x96d34d66) {
            p.setR(min);
            p.setG(min);
        } else if (id === 0x18e440e0 || id === 0xa2bf8e18) {
            p.setB(min);
        } else if (id === 0x71abc1b9) {
            p.setR(min);
        }
        return p;
    }

    /** The image that `setTextures` gave for the identifier, or a color. */
    private static texture(id: number): Image {
        const ids = ReaderBinNeedForSpeed.ids;
        const index = ids === null ? -1 : ids.indexOf(id);

        if (index >= 0) {
            return ReaderBinNeedForSpeed.images!.get(index);
        }
        const size = ReaderBinNeedForSpeed.MISSING_TEXTURE_SIZE;
        const image = new RGBAImageUncompressed();
        image.init(size, size);
        const color = ReaderBinNeedForSpeed.classifyTextureColor(id);
        for (let x = 0; x < image.getXSize(); x++) {
            for (let y = 0; y < image.getYSize(); y++) {
                image.putPixel(x, y, color);
            }
        }
        return image;
    }

    /**
    Adds to the scene a body for each part of the file, up to the number in
    its header or to the end of the file. Throws IOException when the header
    or a part is not as expected.
    */
    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        const file = new BufferedInputStream(new FileInputStream(inSceneFileFd));
        try {
            const input = new _ReaderBinNeedForSpeedStream(file);
            const numParts = ReaderBinNeedForSpeed.readHeader(input);
            for (let i = 0; i < numParts && input.skipUntil(ReaderBinNeedForSpeed.MAGIC_PART); i++) {
                inoutSimpleScene
                    .getSimpleBodies()
                    .add(_ReaderBinNeedForSpeedPart.read(input, ReaderBinNeedForSpeed.texture));
            }
        } finally {
            file.close();
        }
    }

    /** Reads the header and its tables, and gives the number of parts. */
    private static readHeader(input: _ReaderBinNeedForSpeedStream): number {
        // The key and size of the file chunk, and four unknown words
        input.skipWords(6);
        if (
            input.readWord() !== ReaderBinNeedForSpeed.MAGIC_FILE_START ||
            input.readWord() !== ReaderBinNeedForSpeed.HEADER_SIZE
        ) {
            throw new IOException("Not a Need for Speed geometry file: bad header");
        }
        input.skipWords(3);
        const numParts = input.readWord();

        if (!input.skipUntil(ReaderBinNeedForSpeed.MAGIC_PART_TABLE) || Math.trunc(input.readWord() / 8) !== numParts) {
            throw new IOException("Need for Speed part table does not match the header");
        }
        for (let i = 0; i < numParts; i++) {
            input.readWord();
            if (input.readWord() !== 0) {
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "ReaderBinNeedForSpeed.readHeader",
                    "Wrong entry " + i + " in the part table",
                );
            }
        }

        if (input.readWord() !== ReaderBinNeedForSpeed.MAGIC_SECOND_TABLE) {
            throw new IOException("Need for Speed file misses its second table");
        }
        input.skipWords(2 * Math.trunc(input.readWord() / 8));
        return numParts;
    }
}
