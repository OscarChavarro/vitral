import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomPicture } from "../../../media/doom/DoomPicture.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomLumpBytes } from "./DoomLumpBytes.js";

/**
Reads the images of the Doom engine:
- a picture (patches and sprites): width, height, left and top offsets (4
  shorts), the offset of each column in the lump (ints), and each column as
  posts: the row of the post (a byte, 255 ends the column), its length, a
  padding byte, its texels and another padding byte;
- a flat: rows of 64 texels, without transparent texels.
A lump that is not an image throws IOException.
*/
export class DoomPicturePersistence {
    public static readonly FLAT_WIDTH = 64;
    // The largest width and height of a picture
    public static readonly MAXIMUM_SIZE = 4096;

    public static importPicture(input: PersistenceElement, length: number): DoomPicture {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DoomPicturePersistence",
            "vsdk.toolkit.media.doom.DoomPicture",
            "picture",
        );
        const width = lump.readShort(0);
        const height = lump.readShort(2);
        if (
            width <= 0 ||
            height <= 0 ||
            width > DoomPicturePersistence.MAXIMUM_SIZE ||
            height > DoomPicturePersistence.MAXIMUM_SIZE
        ) {
            lump.fail("the size of the picture is not valid");
        }
        const indexes = new ArrayList<number>(width * height);
        const opaque = new ArrayList<number>(width * height);
        for (let i = 0; i < width * height; i++) {
            indexes.add(0);
            opaque.add(0);
        }
        for (let x = 0; x < width; x++) {
            let position = lump.readInt(8 + 4 * x);
            for (let row = lump.readUnsignedByte(position); row !== 0xff; row = lump.readUnsignedByte(position)) {
                const count = lump.readUnsignedByte(position + 1);
                for (let i = 0; i < count; i++) {
                    const y = row + i;
                    if (y < height) {
                        indexes.set(y * width + x, lump.readUnsignedByte(position + 3 + i));
                        opaque.set(y * width + x, 1);
                    }
                }
                position += count + 4;
            }
        }
        return new DoomPicture(width, height, lump.readShort(4), lump.readShort(6), indexes, opaque);
    }

    public static importFlat(input: PersistenceElement, length: number): DoomPicture {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DoomPicturePersistence",
            "vsdk.toolkit.media.doom.DoomPicture",
            "flat",
        );
        const height = Math.trunc(lump.size() / DoomPicturePersistence.FLAT_WIDTH);
        if (height === 0) {
            lump.fail("the flat has no rows");
        }
        const indexes = new ArrayList<number>(DoomPicturePersistence.FLAT_WIDTH * height);
        const opaque = new ArrayList<number>(DoomPicturePersistence.FLAT_WIDTH * height);
        for (let i = 0; i < DoomPicturePersistence.FLAT_WIDTH * height; i++) {
            indexes.add(lump.readUnsignedByte(i));
            opaque.add(1);
        }
        return new DoomPicture(DoomPicturePersistence.FLAT_WIDTH, height, 0, 0, indexes, opaque);
    }
}
