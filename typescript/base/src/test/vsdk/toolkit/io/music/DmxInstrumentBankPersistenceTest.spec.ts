// Translation of cpp/base/src/test/vsdk/toolkit/io/music/DmxInstrumentBankPersistenceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectNe, expectTrue } from "../../GTestAssertions.js";
import { IOException } from "java/io/IOException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DmxInstrumentBankPersistence } from "vsdk/toolkit/io/music/DmxInstrumentBankPersistence.js";
import { DmxInstrumentBank } from "vsdk/toolkit/media/music/DmxInstrumentBank.js";

/**
The tests of DmxInstrumentBankPersistence, with their helpers.
*/
describe("DmxInstrumentBankPersistenceTest", () => {
    const COUNT = DmxInstrumentBank.PROGRAMS + DmxInstrumentBank.PERCUSSIONS;

    /**
    A GENMIDI lump with a header: the instrument i has the flags i % 8, its fine tuning and its fixed note are i,
    the bytes of its voices count from i, the offset of the notes of its first voice is -i and its name is "I" and
    i; the lump has size bytes, or all of them when size is negative
    */
    const lumpOf = (header: string, size: number): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        for (let i = 0; i < DmxInstrumentBankPersistence.HEADER_SIZE; i++) {
            bytes.add(header.charCodeAt(i) & 0xff);
        }
        for (let i = 0; i < COUNT; i++) {
            bytes.add((i % 8) & 0xff);
            bytes.add(0);
            bytes.add(i & 0xff);
            bytes.add(i & 0xff);
            for (let voice = 0; voice < 2; voice++) {
                for (let k = 0; k < 14; k++) {
                    bytes.add((i + k) & 0xff);
                }
                const offset = voice === 0 ? -i : 0;
                bytes.add(offset & 0xff);
                bytes.add((offset >> 8) & 0xff);
            }
        }
        for (let i = 0; i < COUNT; i++) {
            const name = "I" + String(i);
            for (let k = 0; k < DmxInstrumentBankPersistence.NAME_SIZE; k++) {
                bytes.add(k < name.length ? name.charCodeAt(k) & 0xff : 0);
            }
        }
        while (size >= 0 && bytes.size() > size) {
            bytes.remove(bytes.size() - 1);
        }
        return bytes;
    };

    const read = (bytes: ArrayList<number>): DmxInstrumentBank | null => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        let bank: DmxInstrumentBank | null = null;
        try {
            bank = DmxInstrumentBankPersistence.importInstrumentBank(input, bytes.size());
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            bank = null;
        }
        return bank;
    };

    it("ReadsTheInstrumentsTheirVoicesAndTheirNames", () => {
        // Arrange
        const bytes = lumpOf("#OPL_II#", -1);

        // Action
        const bank = read(bytes);

        // Assert: the program 5 and the percussion of the note 36 (the instrument 129)
        expectNe(null, bank);
        expectEq(COUNT, bank!.getCount());
        const program = bank!.getProgram(5);
        expectEq(5, program.getFlags());
        expectTrue(program.isFixedNote());
        expectTrue(program.isDoubleVoice());
        expectEq(5, program.getFineTuning());
        expectEq(5, program.getFixedNote());
        expectEq(5, program.getFirstVoice().getModulator().getTremolo());
        expectEq(10, program.getFirstVoice().getModulator().getLevel());
        expectEq(11, program.getFirstVoice().getFeedback());
        expectEq(12, program.getFirstVoice().getCarrier().getTremolo());
        expectEq(-5, program.getFirstVoice().getBaseNoteOffset());
        expectEq(0, program.getSecondVoice().getBaseNoteOffset());
        expectTrue(program.getName() === "I5");
        expectTrue(bank!.hasPercussion(36));
        expectFalse(bank!.hasPercussion(34));
        expectFalse(bank!.hasPercussion(82));
        expectTrue(bank!.getPercussion(36).getName() === "I129");
    });

    it("DoesNotReadAnotherHeaderNorACutLump", () => {
        // Arrange
        const other = lumpOf("#OPL_I#!", -1);
        const cut = lumpOf("#OPL_II#", lumpOf("#OPL_II#", -1).size() - 1);

        // Action
        const fromOther = read(other);
        const fromCut = read(cut);

        // Assert
        expectEq(null, fromOther);
        expectEq(null, fromCut);
    });
});
