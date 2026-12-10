import { ArrayList } from "../../../../java/util/ArrayList.js";
import { DmxInstrument } from "../../media/music/DmxInstrument.js";
import { DmxInstrumentBank } from "../../media/music/DmxInstrumentBank.js";
import { DmxOplOperator } from "../../media/music/DmxOplOperator.js";
import { DmxOplVoice } from "../../media/music/DmxOplVoice.js";
import { DoomLumpBytes } from "../image/doom/DoomLumpBytes.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Reads the instruments of the OPL music of DMX (the GENMIDI lump): the header "#OPL_II#", the 175 instruments
(DmxInstrumentBank), in records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of
NAME_SIZE characters
*/
export class DmxInstrumentBankPersistence {
    public static readonly HEADER_SIZE = 8;
    public static readonly INSTRUMENT_SIZE = 36;
    public static readonly NAME_SIZE = 32;

    // The size of an operator and of a voice in the records
    private static readonly OPERATOR_SIZE = 6;
    private static readonly VOICE_SIZE = 16;

    /**
    The registers of an operator, a byte each: tremolo, attack, sustain, waveform, scale and level
    */
    private static readOperator(lump: DoomLumpBytes, position: number): DmxOplOperator {
        return new DmxOplOperator(
            lump.readUnsignedByte(position),
            lump.readUnsignedByte(position + 1),
            lump.readUnsignedByte(position + 2),
            lump.readUnsignedByte(position + 3),
            lump.readUnsignedByte(position + 4),
            lump.readUnsignedByte(position + 5),
        );
    }

    /**
    The modulator, the feedback, the carrier, a byte not used and the offset of the notes (16 bits, signed)
    */
    private static readVoice(lump: DoomLumpBytes, position: number): DmxOplVoice {
        return new DmxOplVoice(
            DmxInstrumentBankPersistence.readOperator(lump, position),
            lump.readUnsignedByte(position + DmxInstrumentBankPersistence.OPERATOR_SIZE),
            DmxInstrumentBankPersistence.readOperator(lump, position + DmxInstrumentBankPersistence.OPERATOR_SIZE + 1),
            lump.readShort(position + DmxInstrumentBankPersistence.VOICE_SIZE - 2),
        );
    }

    /**
    The instruments of a lump, or null when the lump does not start with the header. Throws
    IOException when the lump can not be read or is shorter than the instruments and their names.

    Each instrument has its flags (16 bits), the fine tuning, the fixed note, and its two voices
    */
    public static importInstrumentBank(input: PersistenceElement, length: number): DmxInstrumentBank | null {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DmxInstrumentBankPersistence",
            "vsdk.toolkit.media.music.DmxInstrumentBank",
            "instruments",
        );
        const count = DmxInstrumentBank.PROGRAMS + DmxInstrumentBank.PERCUSSIONS;
        if (
            lump.size() < DmxInstrumentBankPersistence.HEADER_SIZE ||
            lump.readText(0, DmxInstrumentBankPersistence.HEADER_SIZE) !== "#OPL_II#"
        ) {
            return null;
        }
        const names = DmxInstrumentBankPersistence.HEADER_SIZE + count * DmxInstrumentBankPersistence.INSTRUMENT_SIZE;
        if (lump.size() < names + count * DmxInstrumentBankPersistence.NAME_SIZE) {
            lump.fail("shorter than the instruments and their names");
        }
        const instruments = new ArrayList<DmxInstrument>();
        for (let i = 0; i < count; i++) {
            const position =
                DmxInstrumentBankPersistence.HEADER_SIZE + i * DmxInstrumentBankPersistence.INSTRUMENT_SIZE;
            instruments.add(
                new DmxInstrument(
                    lump.readShort(position) & 0xffff,
                    lump.readUnsignedByte(position + 2),
                    lump.readUnsignedByte(position + 3),
                    DmxInstrumentBankPersistence.readVoice(lump, position + 4),
                    DmxInstrumentBankPersistence.readVoice(
                        lump,
                        position + 4 + DmxInstrumentBankPersistence.VOICE_SIZE,
                    ),
                    lump.readText(
                        names + i * DmxInstrumentBankPersistence.NAME_SIZE,
                        DmxInstrumentBankPersistence.NAME_SIZE,
                    ),
                ),
            );
        }
        return new DmxInstrumentBank(instruments);
    }
}
