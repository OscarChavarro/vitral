/// <reference lib="webworker" />
import type { DeviceModelMessage, ModelKind } from "./DeviceModels";
import { HeadModel } from "./HeadModel";
import { LoudspeakerModel } from "./LoudspeakerModel";
import { MicrophoneModel } from "./MicrophoneModel";
import { SolidMesh } from "./SolidMesh";
import type { SolidPart } from "./SolidParts";
import { VirtualMicrophoneModel } from "./VirtualMicrophoneModel";
import { VirtualSourceModel } from "./VirtualSourceModel";

// The set operations of the models take some seconds: here they do not stop the page

function send(kind: ModelKind, parts: readonly SolidPart[]): void {
    const message: DeviceModelMessage = {
        kind,
        parts: parts.map(({ solid, finish }) => ({ ...SolidMesh.triangulate(solid), finish })),
    };
    postMessage(message, { transfer: message.parts.flatMap((part) => [part.positions.buffer, part.normals.buffer]) });
}

send("loudspeaker", LoudspeakerModel.createParts());
send("microphone", MicrophoneModel.createParts());
send("virtualMicrophone", VirtualMicrophoneModel.createParts());
send("head", HeadModel.createParts());
send("virtualSource", VirtualSourceModel.createParts());
