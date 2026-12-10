import { Integer } from "../../../../java/lang/Integer.js";
import { NumberFormatException } from "../../../../java/lang/NumberFormatException.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { DmxGusPatch } from "../../media/music/DmxGusPatch.js";
import { DmxGusPatchTable } from "../../media/music/DmxGusPatchTable.js";
import { DoomLumpBytes } from "../image/doom/DoomLumpBytes.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Reads the table of patches of the Gravis UltraSound of DMX (the DMXGUS lump, DMXGUSC in some IWADs): a text with a
line for each instrument and its fields separated by commas (the instrument, its patch with 256, 512, 768 and 1024
KB, and the name of the patch), up to the end of the lump or its first null character. A # starts a comment that goes to the end of the line; the lines with fewer fields,
as the empty ones and the comments, are not patches.
*/
export class DmxGusPatchTablePersistence {
    /// The fields of a line of a patch
    public static readonly FIELDS = 6;

    /**
    The fields of a line without its comment, separated by commas and without the spaces at their ends
    */
    private static splitLine(line: string): ArrayList<string> {
        const fields = new ArrayList<string>();
        const comment = line.indexOf("#");
        const text = comment < 0 ? line : line.substring(0, comment);
        let start = 0;
        for (let comma = text.indexOf(","); comma >= 0; comma = text.indexOf(",", start)) {
            fields.add(text.substring(start, comma).trim());
            start = comma + 1;
        }
        fields.add(text.substring(start).trim());
        return fields;
    }

    /**
    The table of the lump. Throws IOException when the lump can not be read or a number
    of a patch is not a number.
    */
    public static importPatchTable(input: PersistenceElement, length: number): DmxGusPatchTable {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DmxGusPatchTablePersistence",
            "vsdk.toolkit.media.music.DmxGusPatchTable",
            "patches",
        );
        const patches = new ArrayList<DmxGusPatch>();
        let line = "";
        let ended = false;
        for (let i = 0; i <= lump.size() && !ended; i++) {
            const c = i < lump.size() ? lump.readUnsignedByte(i) : 0;
            ended = c === 0;
            if (!ended && c !== 0x0a) {
                line += String.fromCharCode(c);
                continue;
            }
            const fields = DmxGusPatchTablePersistence.splitLine(line);
            line = "";
            if (fields.size() < DmxGusPatchTablePersistence.FIELDS) {
                continue;
            }
            try {
                const memory = new Int32Array(DmxGusPatch.MEMORY_SIZES);
                for (let k = 0; k < DmxGusPatch.MEMORY_SIZES; k++) {
                    memory[k] = Integer.parseInt(fields.get(k + 1));
                }
                patches.add(
                    new DmxGusPatch(
                        Integer.parseInt(fields.get(0)),
                        memory,
                        fields.get(DmxGusPatchTablePersistence.FIELDS - 1),
                    ),
                );
            } catch (e) {
                if (e instanceof NumberFormatException) {
                    lump.fail("a number of a patch is not a number");
                }
                throw e;
            }
        }
        return new DmxGusPatchTable(patches);
    }
}
