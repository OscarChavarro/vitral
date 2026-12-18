import { NumberFormatException } from "../../../../../java/lang/NumberFormatException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomLumpBytes } from "../../image/doom/DoomLumpBytes.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { Integer } from "../../../../../java/lang/Integer.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { SampledInstrumentMap } from "../../../media/music/synthesis/SampledInstrumentMap.js";

/**
Port of `vsdk.toolkit.io.music.doom.DmxGusPatchMapPersistence`.

Reads which patch of the Gravis UltraSound plays each instrument in the Doom engine (the DMXGUS lump, DMXGUSC in some
IWADs) as a `SampledInstrumentMap`. The lump is a text with a line for each instrument and its fields separated by
commas (the instrument, its patch with 256, 512, 768 and 1024 KB in the card, and the name of the patch), up to the end
of the lump or its first null character. A # starts a comment that goes to the end of the line; the lines with fewer
fields, as the empty ones and the comments, are not patches.

What is of DMX stays here: its instruments are the programs of General MIDI and then 128 plus each key of the
percussion, the patch depends on the memory of the card, and its file is the one named in the first line that has that
patch, which is not always the line of the patch itself.
*/
export class DmxGusPatchMapPersistence {
    /// The fields of a line of a patch
    public static readonly FIELDS = 6;

    /// The memory of the cards with all the patches, in kilobytes
    public static readonly WHOLE_MEMORY = 1024;
    private static readonly MEMORY_STEP = 256;
    private static readonly MEMORY_SIZES = 4;
    private static readonly FIRST_PERCUSSION = 128;
    private static readonly INSTRUMENTS = DmxGusPatchMapPersistence.FIRST_PERCUSSION + GeneralMidi.KEYS;

    private constructor() {}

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
    The map of the lump. Throws IOException when the lump can not be read or a number of a patch is not a number.
    @param memory the memory of the card, in kilobytes
    */
    public static importPatchMap(input: PersistenceElement, length: number, memory: number): SampledInstrumentMap {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DmxGusPatchMapPersistence",
            "vsdk.toolkit.media.music.synthesis.SampledInstrumentMap",
            "patches",
        );
        const map = new SampledInstrumentMap();
        const fileOfPatch = new Array<string>(DmxGusPatchMapPersistence.INSTRUMENTS).fill("");
        let line = "";
        let ended = false;
        for (let i = 0; i <= lump.size() && !ended; i++) {
            const c = i < lump.size() ? lump.readUnsignedByte(i) : 0;
            ended = c === 0;
            if (!ended && c !== 0x0a) {
                line += String.fromCharCode(c);
                continue;
            }
            const fields = DmxGusPatchMapPersistence.splitLine(line);
            line = "";
            if (fields.size() < DmxGusPatchMapPersistence.FIELDS) {
                continue;
            }
            try {
                DmxGusPatchMapPersistence.addPatch(map, fileOfPatch, fields, memory);
            } catch (e) {
                if (e instanceof NumberFormatException) {
                    lump.fail("a number of a patch is not a number");
                }
                throw e;
            }
        }
        return map;
    }

    private static addPatch(
        map: SampledInstrumentMap,
        fileOfPatch: string[],
        fields: ArrayList<string>,
        memory: number,
    ): void {
        const numbers: number[] = new Array<number>(1 + DmxGusPatchMapPersistence.MEMORY_SIZES).fill(0);
        for (let i = 0; i < numbers.length; i++) {
            numbers[i] = Integer.parseInt(fields.get(i));
        }
        const instrument = numbers[0]!;
        const patch =
            numbers[
                Math.max(
                    1,
                    Math.min(
                        DmxGusPatchMapPersistence.MEMORY_SIZES,
                        Math.trunc(memory / DmxGusPatchMapPersistence.MEMORY_STEP),
                    ),
                )
            ]!;
        if (
            !DmxGusPatchMapPersistence.isOfGeneralMidi(instrument) ||
            patch < 0 ||
            patch >= DmxGusPatchMapPersistence.INSTRUMENTS
        ) {
            return;
        }
        if (fileOfPatch[patch]!.length === 0) {
            fileOfPatch[patch] = fields.get(DmxGusPatchMapPersistence.FIELDS - 1);
        }
        if (instrument < DmxGusPatchMapPersistence.FIRST_PERCUSSION) {
            map.setProgramFile(instrument, fileOfPatch[patch]!);
        } else {
            map.setPercussionFile(instrument - DmxGusPatchMapPersistence.FIRST_PERCUSSION, fileOfPatch[patch]!);
        }
    }

    private static isOfGeneralMidi(instrument: number): boolean {
        const key = instrument - DmxGusPatchMapPersistence.FIRST_PERCUSSION;
        return (
            (instrument >= 0 && instrument < DmxGusPatchMapPersistence.FIRST_PERCUSSION) ||
            (key >= GeneralMidi.FIRST_PERCUSSION_KEY && key <= GeneralMidi.LAST_PERCUSSION_KEY)
        );
    }
}
