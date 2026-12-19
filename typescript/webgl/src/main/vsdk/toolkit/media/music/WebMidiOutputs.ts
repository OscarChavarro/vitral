import { MidiDeviceOutput, type MidiOutput, MidiPortSynthesizer } from "@vitral/base";
import { WebSilentSoundDevice } from "../sound/WebSilentSoundDevice.js";
import { WebMidiOutputPort } from "./WebMidiOutputPort.js";

/**
The outputs of the Web MIDI API as outputs of a `MidiPlayer`: the synthesizers, the programs and the keyboards of the
computer where the browser is. The browser asks the user for its permission, and gives the API only to the pages served
with HTTPS, or from the same computer.
*/
export class WebMidiOutputs {
    private access: MIDIAccess | null = null;

    /**
    Asks for the access, once.
    @param changed called when a port is connected or disconnected
    @returns why there is no access, or null when there is
    */
    public async open(changed: () => void): Promise<string | null> {
        if (this.access !== null) {
            return null;
        }
        if (!window.isSecureContext) {
            return "MIDI outputs need this page to be open with HTTPS";
        }
        if (typeof navigator.requestMIDIAccess !== "function") {
            return "This browser has no Web MIDI";
        }
        try {
            this.access = await navigator.requestMIDIAccess();
        } catch {
            return "The browser did not give access to the MIDI outputs";
        }
        this.access.addEventListener("statechange", changed);
        return null;
    }

    /** Asks for the access only when the user gave the permission before: the browser shows nothing. */
    public async openWhenGranted(changed: () => void): Promise<void> {
        try {
            const permission = await navigator.permissions.query({ name: "midi" as PermissionName });
            if (permission.state === "granted") {
                await this.open(changed);
            }
        } catch {
            // This browser does not know the permission
        }
    }

    /** Whether the user gave the access. */
    public isOpen(): boolean {
        return this.access !== null;
    }

    /** An output for each port connected now; two ports with the same name get a number. */
    public list(): MidiOutput[] {
        const names = new Map<string, number>();
        const outputs: MidiOutput[] = [];
        this.access?.outputs.forEach((output) => {
            const port = new WebMidiOutputPort(output);
            if (!port.isConnected()) {
                return;
            }
            const count = (names.get(port.getName()) ?? 0) + 1;
            names.set(port.getName(), count);
            const name = count === 1 ? port.getName() : `${port.getName()} (${count})`;
            outputs.push(new MidiDeviceOutput(name, new MidiPortSynthesizer(port), new WebSilentSoundDevice()));
        });
        return outputs;
    }
}
