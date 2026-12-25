// Translation of java/base/src/test/vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistenceTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectNe, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { DmxInstrumentBankPersistence } from "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MonitoredPersistenceElement } from "vsdk/toolkit/io/MonitoredPersistenceElement.js";
import { PersistenceOperation } from "vsdk/toolkit/io/PersistenceOperation.js";
import type { FmInstrumentBank } from "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.js";
import { GeneralMidi } from "vsdk/toolkit/media/music/GeneralMidi.js";
import { OplRegisters } from "vsdk/toolkit/media/music/synthesis/OplRegisters.js";
import { IOException } from "java/io/IOException.js";

/**
The tests of DmxInstrumentBankPersistence, with their helpers.
*/
describe("DmxInstrumentBankPersistenceTest", () => {
    const COUNT = GeneralMidi.PROGRAMS + DmxInstrumentBankPersistence.PERCUSSIONS;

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
            bytes.add(i % 8);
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

    const read = (bytes: ArrayList<number>): FmInstrumentBank | null => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        let bank: FmInstrumentBank | null = null;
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

        // Assert: the program 5, with a fixed note, the program 2, without it, and the percussion of the key 37 (the
        // instrument 130), which has none either
        expectNe(null, bank);
        expectEq(GeneralMidi.PROGRAMS, bank!.getProgramCount());
        expectEq(DmxInstrumentBankPersistence.PERCUSSIONS, bank!.getPercussionCount());
        const program = bank!.getProgram(5);
        const voice = program.getFirstVoice();
        expectTrue(program.hasFixedKey());
        expectTrue(program.isDoubleVoice());
        expectEq(5, program.getFixedKey());
        expectNear((5 - 128) / 64.0, program.getDetune(), 1.0e-9);
        expectEq(5, OplRegisters.flagsOf(voice.getModulator()));
        expectEq(6, OplRegisters.attackAndDecayOf(voice.getModulator()));
        expectEq(7, OplRegisters.sustainAndReleaseOf(voice.getModulator()));
        expectEq(0, OplRegisters.waveformOf(voice.getModulator()));
        expectEq(10, OplRegisters.levelsOf(voice.getModulator()));
        expectEq(11, OplRegisters.connectionOf(voice));
        expectEq(0, OplRegisters.levelsOf(voice.getCarrier()));
        expectEq(12, voice.getKeyOffset());
        expectTrue(program.getName() === "I5");
        expectFalse(bank!.getProgram(2).hasFixedKey());
        expectFalse(bank!.getProgram(2).isDoubleVoice());
        expectEq(10, bank!.getProgram(2).getFirstVoice().getKeyOffset());
        expectEq(12, bank!.getProgram(2).getSecondVoice().getKeyOffset());
        expectTrue(bank!.hasPercussion(36));
        expectFalse(bank!.hasPercussion(34));
        expectFalse(bank!.hasPercussion(82));
        expectTrue(bank!.getPercussion(37).getName() === "I130");
        expectEq(60, bank!.getPercussion(37).getFixedKey());
        expectEq(12 - 130, bank!.getPercussion(37).getFirstVoice().getKeyOffset());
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

    it("tellsWhatEachFieldIs", () => {
        // Arrange
        const bytes = lumpOf("#OPL_II#", -1);
        const texts = new ArrayList<string>();
        const input = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(Uint8Array.from(bytes)), (e) => {
            if (e.getOperation() === PersistenceOperation.LABEL_END && e.getValue() !== null) {
                texts.add(String(e.getLabelName()) + "=" + String(e.getValue()!));
            }
        });

        // Action
        DmxInstrumentBankPersistence.importInstrumentBank(input, bytes.size());

        // Assert: the instrument 0 has three fields, two voices of two operators of six registers with the feedback
        // and the offset, and the label of each voice and its own one
        const count = 3 + 2 * (2 * 6 + 2) + 2 + 1;
        expectEq(COUNT * count, texts.size());
        expectEq("flags=0: one voice", texts.get(0));
        expectEq("fineTuning=0: -200 cents in the second voice", texts.get(1));
        expectEq("fixedNote=0: not used", texts.get(2));
        expectEq("tremoloVibrato=0x00: factor 0.5, not held", texts.get(3));
        expectEq("level=0x05: -3.75 dB", texts.get(8));
        expectEq("feedback=0x06: the modulator moves the carrier, feedback 3", texts.get(9));
        expectEq("level=0x0C: -9 dB, not used", texts.get(15));
        expectEq("noteOffset=0 semitones", texts.get(16));
        expectEq("voice=played", texts.get(17));
        expectEq("voice=not played", texts.get(32));
        expectEq("instrument=I0", texts.get(33));
        expectEq("flags=5: two voices, fixed note", texts.get(5 * count));
        expectEq("instrument=I130, percussion key 37", texts.get(131 * count - 1));
    });
});
