import { GeneralMidi } from "@vitral/base/vsdk/toolkit/media/music/GeneralMidi";
import { FluidSynthSynthesizer, type FluidSynthModule } from "./FluidSynthSynthesizer.js";
import { MidiWorkerPlayer } from "./MidiWorkerPlayer.js";
import type { MidiLiveWorkletWave, MidiWorkletOrder } from "./MidiWorkletMessages.js";
import { WaveTableLivePlayer } from "./WaveTableLivePlayer.js";
import type {
    WaveTableBank,
    WaveTableLive,
    WaveTableLiveOrder,
    WaveTableMusic,
    WaveTableOrder,
} from "./WaveTableMessages.js";

declare function importScripts(...urls: string[]): void;

/** What the script of the module leaves in the worker */
declare const FluidSynthModule: (options: { locateFile(name: string): string }) => Promise<FluidSynthModule>;

/**
Plays with FluidSynth in a worker, and sends its samples to the thread of the sound. The orders that come before what
they need wait for it. `WaveTableWorkerEngine` and `WaveTableLiveEngine` are its side in the page, which ends it.

This file is not imported by the page: `scripts/bundleWorklet.mjs` puts it, with all it needs, in `WaveTableWorkerCode`.
*/
abstract class WaveTableWorker<Order, Player extends { take(order: Order): void }> {
    private readonly waiting: Order[] = [];
    private player: Player | null = null;

    protected openModule(script: string): Promise<FluidSynthModule> {
        importScripts(script);
        const module = FluidSynthModule({ locateFile: (name) => new URL(name, script).href });
        module.catch(WaveTableWorker.fail);
        return module;
    }

    protected takeOrder(order: Order): void {
        if (this.player === null) {
            this.waiting.push(order);
        } else {
            this.player.take(order);
        }
    }

    protected start(opened: Promise<Player>): void {
        opened
            .then((player) => {
                this.waiting.splice(0).forEach((order) => player.take(order));
                this.player = player;
            })
            .catch(WaveTableWorker.fail);
    }

    /** The page knows only of the errors that are not in a promise */
    private static fail(this: void, error: unknown): void {
        setTimeout(() => {
            throw error;
        });
    }
}

/** A MIDI sequence, which starts when its instruments are there. */
class WaveTableMusicWorker extends WaveTableWorker<MidiWorkletOrder, MidiWorkerPlayer> {
    private readonly module: Promise<FluidSynthModule>;

    public constructor(private readonly music: WaveTableMusic) {
        super();
        this.module = this.openModule(music.module);
    }

    public take(order: WaveTableOrder): void {
        if (order.kind === "instruments") {
            this.start(this.open(order));
        } else {
            this.takeOrder(order);
        }
    }

    private async open(bank: WaveTableBank): Promise<MidiWorkerPlayer> {
        const synthesizer = new FluidSynthSynthesizer(await this.module, bank, this.music.sampleRate);
        return new MidiWorkerPlayer(this.music.sequence, synthesizer, this.music);
    }
}

/** The notes of the moment, with the instruments that come. */
class WaveTableLiveWorker extends WaveTableWorker<WaveTableLiveOrder, WaveTableLivePlayer> {
    /** The bank before the first instrument comes */
    private static readonly EMPTY: WaveTableBank = {
        kind: "instruments",
        instruments: [],
        programs: new Array<number>(GeneralMidi.PROGRAMS).fill(-1),
        percussions: new Array<number>(GeneralMidi.KEYS).fill(-1),
    };

    public constructor(live: WaveTableLive) {
        super();
        this.start(this.open(live));
    }

    public take(order: WaveTableLiveOrder): void {
        this.takeOrder(order);
    }

    private async open(live: WaveTableLive): Promise<WaveTableLivePlayer> {
        const module = await this.openModule(live.module);
        const synthesizer = new FluidSynthSynthesizer(module, WaveTableLiveWorker.EMPTY, live.sampleRate);
        const page = self as unknown as { postMessage(wave: MidiLiveWorkletWave): void };
        return new WaveTableLivePlayer(synthesizer, live, (wave) => page.postMessage(wave));
    }
}

// The first message is the music, or that there is none, and the next ones the orders and the instruments
self.onmessage = (first: MessageEvent) => {
    const start = first.data as WaveTableMusic | WaveTableLive;
    if ("kind" in start) {
        const worker = new WaveTableLiveWorker(start);
        self.onmessage = (event: MessageEvent) => worker.take(event.data as WaveTableLiveOrder);
    } else {
        const worker = new WaveTableMusicWorker(start);
        self.onmessage = (event: MessageEvent) => worker.take(event.data as WaveTableOrder);
    }
};
