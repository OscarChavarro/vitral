import { GeneralMidi } from "./GeneralMidi.js";
import type { MidiEvent } from "./MidiEvent.js";
import { MidiEventCommand } from "./MidiEventCommand.js";
import { MidiEventController } from "./MidiEventController.js";
import type { MidiOutputPort } from "./MidiOutputPort.js";
import type { MidiSynthesizer } from "./MidiSynthesizer.js";

/**
Port of `vsdk.toolkit.media.music.MidiPortSynthesizer`.

The synthesizer at the other side of a `MidiOutputPort`, as a `MidiSynthesizer`:
it has the instruments and the loudspeaker, so this one gives silence, and what
it sends are the messages, each one with the time of its frame. The device of
its `MidiPlayer` only has to ask for the frames at their pace.

The values of the channels before the first note are sent once, and not one by
one: going to a position does not send all the messages before it.

A channel that is not audible has the volume 0 in the port.
*/
export class MidiPortSynthesizer implements MidiSynthesizer {
    private static readonly NOT_GIVEN = -1;
    private static readonly BITS_OF_A_NUMBER = 7;
    private readonly port: MidiOutputPort;
    private readonly programs: number[];
    private readonly bends: number[];

    /// The values of the controllers of each channel, one channel after the other
    private readonly controllers: number[];
    private readonly audible: boolean[];

    /// Whether the port received something in the channel after it was silenced
    private readonly used: boolean[];

    /// Whether the port does not have the values of the channel yet
    private readonly pending: boolean[];
    private sampleRate: number;

    /// The time of the port for the frame 0, known when the first ones are asked for
    private origin: number;
    private started: boolean;
    private frames: number;

    public constructor(inPort: MidiOutputPort) {
        this.port = inPort;
        this.programs = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.bends = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.controllers = new Array<number>(GeneralMidi.CHANNELS * (GeneralMidi.LAST_VALUE + 1)).fill(0);
        this.audible = new Array<boolean>(GeneralMidi.CHANNELS).fill(false);
        this.used = new Array<boolean>(GeneralMidi.CHANNELS).fill(false);
        this.pending = new Array<boolean>(GeneralMidi.CHANNELS).fill(false);
        for (let i = 0; i < GeneralMidi.CHANNELS; i++) {
            this.audible[i] = true;
            this.used[i] = false;
        }
        this.sampleRate = 44100.0;
        this.origin = 0.0;
        this.started = false;
        this.frames = 0;
        this.forgetValues();
    }

    private forgetValues(): void {
        for (let i = 0; i < this.controllers.length; i++) {
            this.controllers[i] = MidiPortSynthesizer.NOT_GIVEN;
        }
        for (let i = 0; i < GeneralMidi.CHANNELS; i++) {
            this.programs[i] = 0;
            this.bends[i] = GeneralMidi.CENTERED_BEND;
            this.controllers[MidiPortSynthesizer.indexOf(i, MidiEventController.VOLUME.getNumber())] =
                GeneralMidi.DEFAULT_VOLUME;
            this.controllers[MidiPortSynthesizer.indexOf(i, MidiEventController.PAN.getNumber())] =
                GeneralMidi.CENTERED_PAN;
            this.pending[i] = true;
        }
    }

    private static indexOf(channel: number, controller: number): number {
        return channel * (GeneralMidi.LAST_VALUE + 1) + controller;
    }

    public reset(inSampleRate: number): void {
        for (let i = 0; i < GeneralMidi.CHANNELS; i++) {
            if (this.used[i]!) {
                this.sendController(i, MidiEventController.ALL_NOTES_OFF.getNumber(), 0);
                this.sendController(i, MidiEventController.ALL_SOUNDS_OFF.getNumber(), 0);
                this.used[i] = false;
            }
        }
        this.sampleRate = inSampleRate;
        this.started = false;
        this.frames = 0;
        this.forgetValues();
    }

    /**
    The time of the port for the next frame. The frames that are asked for late
    move the next ones, which keep their distances.
    */
    private timeOfTheNextFrame(): number {
        const now = this.port.getTime();
        const seconds = this.frames / this.sampleRate;
        if (!this.started || this.origin + seconds < now) {
            this.origin = now - seconds;
            this.started = true;
        }
        return this.origin + seconds;
    }

    private sendController(channel: number, controller: number, value: number): void {
        this.sendMessage(MidiEventCommand.CONTROL_CHANGE, channel, controller, value);
    }

    private sendMessage(command: MidiEventCommand, channel: number, first: number, second: number): void {
        const message: Uint8Array = new Uint8Array(1 + command.getNumberCount());
        message[0] = command.getStatus() | channel;
        message[1] = first;
        if (message.length > 2) {
            message[2] = second;
        }
        this.port.send(message, this.timeOfTheNextFrame());
    }

    private sendVolume(channel: number): void {
        const volume = MidiEventController.VOLUME.getNumber();
        this.sendController(
            channel,
            volume,
            this.audible[channel]! ? this.controllers[MidiPortSynthesizer.indexOf(channel, volume)]! : 0,
        );
    }

    private sendBend(channel: number): void {
        this.sendMessage(
            MidiEventCommand.PITCH_BEND,
            channel,
            this.bends[channel]! & GeneralMidi.LAST_VALUE,
            this.bends[channel]! >> MidiPortSynthesizer.BITS_OF_A_NUMBER,
        );
    }

    /**
    Sends the values of a channel that the port does not have
    */
    private sendPendingValues(channel: number): void {
        if (!this.pending[channel]!) {
            return;
        }
        this.pending[channel] = false;
        this.used[channel] = true;
        this.sendController(channel, MidiEventController.RESET_ALL.getNumber(), 0);
        for (let i = 0; i <= GeneralMidi.LAST_VALUE; i++) {
            const value = this.controllers[MidiPortSynthesizer.indexOf(channel, i)]!;
            if (value !== MidiPortSynthesizer.NOT_GIVEN && i !== MidiEventController.VOLUME.getNumber()) {
                this.sendController(channel, i, value);
            }
        }
        this.sendVolume(channel);
        // After the banks of instruments, which are controllers
        this.sendMessage(MidiEventCommand.PROGRAM_CHANGE, channel, this.programs[channel]!, 0);
        this.sendBend(channel);
    }

    public processEvent(event: MidiEvent): void {
        if (!event.isOfChannel()) {
            return;
        }
        const channel = event.getChannel();
        switch (event.getCommand()) {
            case MidiEventCommand.PROGRAM_CHANGE:
                this.programs[channel] = event.getData(0);
                if (!this.pending[channel]!) {
                    this.sendMessage(MidiEventCommand.PROGRAM_CHANGE, channel, this.programs[channel]!, 0);
                }
                break;
            case MidiEventCommand.PITCH_BEND:
                this.bends[channel] = event.getBend();
                if (!this.pending[channel]!) {
                    this.sendBend(channel);
                }
                break;
            case MidiEventCommand.CONTROL_CHANGE:
                this.changeController(channel, event);
                break;
            default:
                this.sendPendingValues(channel);
                this.sendMessage(
                    event.getCommand(),
                    channel,
                    event.getData(0),
                    event.getDataCount() > 1 ? event.getData(1) : 0,
                );
                break;
        }
    }

    private changeController(channel: number, event: MidiEvent): void {
        const number = event.getData(0);
        // The last ones are orders to the channel, and not values that it keeps
        if (number < MidiEventController.ALL_SOUNDS_OFF.getNumber()) {
            this.controllers[MidiPortSynthesizer.indexOf(channel, number)] = event.getData(1);
        }
        if (this.pending[channel]!) {
            return;
        }
        if (event.getController() === MidiEventController.VOLUME) {
            this.sendVolume(channel);
        } else {
            this.sendController(channel, number, event.getData(1));
        }
    }

    public setChannelAudible(channel: number, inAudible: boolean): void {
        if (this.audible[channel]! === inAudible) {
            return;
        }
        this.audible[channel] = inAudible;
        if (!this.pending[channel]!) {
            this.sendVolume(channel);
        }
    }

    /**
    Silence: what is heard comes from the port
    */
    /// BORROW: `samplesRef`: valid during the call
    public render(samplesRef: Int16Array, firstFrame: number, inFrames: number): void {
        this.timeOfTheNextFrame();
        for (let i = 2 * firstFrame; i < 2 * (firstFrame + inFrames); i++) {
            samplesRef[i] = 0;
        }
        this.frames += inFrames;
    }
}
