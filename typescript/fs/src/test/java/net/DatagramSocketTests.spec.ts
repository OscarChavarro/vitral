import { existsSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { Worker } from "node:worker_threads";
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { BindException } from "@vitral/base/java/net/BindException";
import { DatagramPacket } from "@vitral/base/java/net/DatagramPacket";
import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";
import { UnknownHostException } from "@vitral/base/java/net/UnknownHostException";
import { DatagramSocket } from "../../../main/java/net/DatagramSocket.js";

/*
The threads of closeEndsTheReceptions can not use the aliases of this test
runner, so they load the compiled packages (`npm run build` first, as
`npm run verify` does).
*/
const socketModule: URL = new URL("../../../../dist/java/net/DatagramSocket.js", import.meta.url);
const packetModule: URL = new URL("../../../../../base/dist/java/net/DatagramPacket.js", import.meta.url);

const receiverSource = `
const { workerData, parentPort } = require("node:worker_threads");
(async () => {
    const { DatagramSocket } = await import(workerData.socketModule);
    const { DatagramPacket } = await import(workerData.packetModule);
    const socket = new DatagramSocket(workerData.memory);
    const packet = new DatagramPacket(new Uint8Array(1), 1);
    parentPort.postMessage("ready");
    let ended = false;
    try {
        socket.receive(packet);
    } catch (exception) {
        ended = exception.name === "SocketException";
    }
    parentPort.postMessage(ended);
})().catch((error) => { throw error; });
`;

class Receiver {
    private readonly worker: Worker;
    public readonly ready: Promise<void>;
    public readonly ended: Promise<boolean>;

    public constructor(socket: DatagramSocket) {
        this.worker = new Worker(receiverSource, {
            eval: true,
            workerData: {
                socketModule: socketModule.href,
                packetModule: packetModule.href,
                memory: socket.getSharedMemory(),
            },
        });
        this.ready = new Promise<void>((resolve) => {
            this.worker.once("message", () => resolve());
        });
        this.ended = new Promise<boolean>((resolve, reject) => {
            this.worker.on("message", (message: unknown) => {
                if (typeof message === "boolean") resolve(message);
            });
            this.worker.once("error", reject);
        });
    }
}

describe("DatagramSocketTests", () => {
    it("addresses", () => {
        expect(InetAddress.getByName("127.0.0.1").getHostAddress()).toBe("127.0.0.1");
        expect(InetAddress.getByName("").getHostAddress()).toBe("127.0.0.1");
        expect(InetAddress.getByName("255.255.255.255").getHostAddress()).toBe("255.255.255.255");
        expect(InetAddress.getByName("localhost").isLoopbackAddress()).toBe(true);
        expect(InetAddress.getByName("0.0.0.0").isAnyLocalAddress()).toBe(true);
        expect(InetAddress.getByName("127.0.0.1").equals(InetAddress.getLoopbackAddress())).toBe(true);
        expect(InetAddress.getByName("10.1.2.3").equals(InetAddress.getByName("10.1.2.4"))).toBe(false);
        // The values of Java
        expect(InetAddress.getLoopbackAddress().hashCode()).toBe(2130706433);
        expect(InetAddress.getByName("255.255.255.255").hashCode()).toBe(-1);
        expect(() => InetAddress.getByName("no.such.host.invalid")).toThrow(UnknownHostException);

        const bytes: Uint8Array = Uint8Array.of(10, 1, 2, 250);
        const address: InetAddress = InetAddress.getByAddress(bytes);
        expect(address.getHostAddress()).toBe("10.1.2.250");
        expect(address.getAddress()[3]).toBe(250);
        expect(() => InetAddress.getByAddress(bytes.subarray(0, 3))).toThrow(UnknownHostException);
    });

    it("sendsAndReceives", () => {
        const a: DatagramSocket = new DatagramSocket();
        const b: DatagramSocket = new DatagramSocket();
        expect(a.getLocalPort()).toBeGreaterThan(0);
        expect(a.getLocalPort()).not.toBe(b.getLocalPort());

        const data: Uint8Array = Uint8Array.of(1, 2, 3, 4, 5, 6);
        const buffer: Uint8Array = Uint8Array.of(0, 0, 0, 0, 99);
        const received: DatagramPacket = new DatagramPacket(buffer, 4);
        expect(received.getAddress()).toBeNull();

        // What does not fit is lost
        a.send(new DatagramPacket(data, 1, 5, InetAddress.getLoopbackAddress(), b.getLocalPort()));
        b.receive(received);
        expect(received.getLength()).toBe(4);
        expect(buffer[0]).toBe(2);
        expect(buffer[3]).toBe(5);
        expect(buffer[4]).toBe(99);
        expect(received.getAddress()!.isLoopbackAddress()).toBe(true);
        expect(received.getPort()).toBe(a.getLocalPort());

        // A short datagram does not limit the next one; setLength does
        const two: DatagramPacket = new DatagramPacket(data, 2, InetAddress.getLoopbackAddress(), b.getLocalPort());
        const four: DatagramPacket = new DatagramPacket(data, 4, InetAddress.getLoopbackAddress(), b.getLocalPort());
        a.send(two);
        b.receive(received);
        expect(received.getLength()).toBe(2);
        a.send(four);
        b.receive(received);
        expect(received.getLength()).toBe(4);
        received.setLength(1);
        a.send(four);
        b.receive(received);
        expect(received.getLength()).toBe(1);

        // The received packet goes back to its sender
        b.send(received);
        const answer: DatagramPacket = new DatagramPacket(buffer, 4);
        a.receive(answer);
        expect(answer.getLength()).toBe(1);
        expect(answer.getPort()).toBe(b.getLocalPort());

        a.close();
        b.close();
    });

    it("wrongArguments", () => {
        const socket: DatagramSocket = new DatagramSocket();
        const data: Uint8Array = Uint8Array.of(0, 0);
        expect(() => new DatagramSocket(70000)).toThrow(IllegalArgumentException);
        expect(() => new DatagramSocket(socket.getLocalPort())).toThrow(BindException);
        expect(() => new DatagramPacket(data, -1)).toThrow(IllegalArgumentException);
        expect(() => new DatagramPacket(data, 1, InetAddress.getLoopbackAddress(), 70000)).toThrow(
            IllegalArgumentException,
        );
        expect(() => socket.send(new DatagramPacket(data, 2))).toThrow(IllegalArgumentException);
        socket.close();
    });

    it("closeEndsTheReceptions", async () => {
        expect(existsSync(fileURLToPath(socketModule)), "build @vitral/fs first").toBe(true);
        const socket: DatagramSocket = new DatagramSocket();
        const first: Receiver = new Receiver(socket);
        const second: Receiver = new Receiver(socket);
        await Promise.all([first.ready, second.ready]);
        await new Promise((resolve) => setTimeout(resolve, 50));
        socket.close();
        expect(await first.ended).toBe(true);
        expect(await second.ended).toBe(true);

        expect(socket.isClosed()).toBe(true);
        expect(socket.getLocalPort()).toBe(-1);
        const data: Uint8Array = Uint8Array.of(0);
        const packet: DatagramPacket = new DatagramPacket(data, 1, InetAddress.getLoopbackAddress(), 9);
        expect(() => socket.send(packet)).toThrow(SocketException);
        expect(() => socket.receive(packet)).toThrow(SocketException);
        socket.close();
    });
});
