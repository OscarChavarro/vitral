import {
    ArrayList,
    GusPatchPersistence,
    type MidiSequence,
    type PersistenceElement,
    SampledInstrumentBank,
    type SampledInstrumentMap,
} from "@vitral/base";

/**
The patches of the instruments of a `SampledInstrumentMap`, which are asked for when a music plays them, once each one:
the host gives each file when its data arrived, such as a stream of its server.
*/
export class WaveTablePatches {
    private readonly bank: SampledInstrumentBank;
    private readonly absent = new Set<string>();
    private loading: Promise<void> = Promise.resolve();

    /**
    @param open gives a file by its name, with its extension, or null when there is none
    */
    public constructor(
        map: SampledInstrumentMap,
        private readonly open: (fileName: string) => Promise<PersistenceElement | null>,
    ) {
        this.bank = new SampledInstrumentBank(map);
    }

    /**
    The bank when it has the instruments of a music. The ones whose file can not be read are silent; the promise is
    rejected when it is so with all of them.
    */
    public async load(sequence: MidiSequence): Promise<SampledInstrumentBank> {
        const files = this.bank.getMap().getFilesOf(sequence);
        // One music after the other, so that none asks for a file that another one is waiting for
        const loaded = this.loading.then(() => this.loadFiles(files));
        this.loading = loaded.catch(() => undefined);
        await loaded;
        return this.bank;
    }

    private async loadFiles(files: ArrayList<string>): Promise<void> {
        const wanted: Promise<void>[] = [];
        let found = files.size() === 0;
        let refusal: unknown = null;
        for (let i = 0; i < files.size(); i++) {
            const file = files.get(i);
            if (this.absent.has(file)) {
                continue;
            }
            const one = new ArrayList<string>();
            one.add(file);
            wanted.push(
                GusPatchPersistence.importFiles(this.open, one, this.bank).then(
                    () => {
                        found = true;
                    },
                    (error: unknown) => {
                        this.absent.add(file);
                        refusal = error;
                    },
                ),
            );
        }
        await Promise.all(wanted);
        if (!found) {
            // They are asked for again the next time
            this.absent.clear();
            throw refusal instanceof Error ? refusal : new Error("The patches of the music could not be read");
        }
    }
}
