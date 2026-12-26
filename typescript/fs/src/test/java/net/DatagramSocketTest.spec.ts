import { existsSync } from "node:fs";
import { hostname } from "node:os";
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

describe("DatagramSocketTest", () => {
    // The values of Java
    it("nameThatAnAddressWasMadeWith", () => {
        // Action / Assert
        expect(InetAddress.getLoopbackAddress().getHostName()).toBe("localhost");
        expect(InetAddress.getByName("").getHostName()).toBe("localhost");
        expect(InetAddress.getByName("LocalHost").getHostName()).toBe("LocalHost");
        expect(InetAddress.getByName("LocalHost").equals(InetAddress.getByName("127.0.0.1"))).toBe(true);
    });

    it("nameOfAnAddressMadeWithoutIt", () => {
        // Action
        const name: string = InetAddress.getByName("127.0.0.1").getHostName();

        // Assert: it is a name that has the address, or the address itself
        expect(InetAddress.getByName(name).equals(InetAddress.getLoopbackAddress())).toBe(true);
        expect(InetAddress.getByAddress([127, 0, 0, 1]).getHostName()).toBe(name);
        expect(InetAddress.getByName("0.0.0.0").getHostName()).toBe("0.0.0.0");
    });

    it("localHost", () => {
        // 1. Arrange
        const name: string = hostname();
        let local: InetAddress | null = null;
        let message: string = "";

        // Action
        try {
            local = InetAddress.getLocalHost();
        } catch (exception) {
            message = (exception as UnknownHostException).message;
        }

        // Assert: the name of this machine may have no address
        if (local === null) {
            expect(message.startsWith(name + ": " + name + ": ")).toBe(true);
        } else {
            expect(local.getHostName()).toBe(name);
            expect(local.equals(InetAddress.getByName(name))).toBe(true);
        }
    });

    it("addressesOfPrivateNetworks", () => {
        // 1. Arrange
        const isPrivate = (host: string): boolean => InetAddress.getByName(host).isSiteLocalAddress();

        // Assert
        expect(["10.0.0.1", "172.16.0.1", "172.31.255.1", "192.168.4.5"].every(isPrivate)).toBe(true);
        expect(["172.15.0.1", "172.32.0.1", "192.167.0.1", "127.0.0.1", "8.8.8.8"].some(isPrivate)).toBe(false);
    });

    it("addresses", () => {
        // 1. Arrange
        const bytes: Uint8Array = Uint8Array.of(10, 1, 2, 250);

        // Assert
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

        // Action / Assert
        expect(() => InetAddress.getByName("no.such.host.invalid")).toThrow(UnknownHostException);

        // Action
        const address: InetAddress = InetAddress.getByAddress(bytes);

        // Assert
        expect(address.getHostAddress()).toBe("10.1.2.250");
        expect(address.getAddress()[3]).toBe(250);

        // Action / Assert
        expect(() => InetAddress.getByAddress(bytes.subarray(0, 3))).toThrow(UnknownHostException);
    });

    it("sendsAndReceives", () => {
        // Action
        const a: DatagramSocket = new DatagramSocket();
        const b: DatagramSocket = new DatagramSocket();

        // Assert
        expect(a.getLocalPort()).toBeGreaterThan(0);
        expect(a.getLocalPort()).not.toBe(b.getLocalPort());

        // 1. Arrange
        const data: Uint8Array = Uint8Array.of(1, 2, 3, 4, 5, 6);
        const buffer: Uint8Array = Uint8Array.of(0, 0, 0, 0, 99);
        const received: DatagramPacket = new DatagramPacket(buffer, 4);

        // Action
        // What does not fit is lost
        a.send(new DatagramPacket(data, 1, 5, InetAddress.getLoopbackAddress(), b.getLocalPort()));

        // Assert
        expect(received.getAddress()).toBeNull();

        // Action
        b.receive(received);

        // A short datagram does not limit the next one; setLength does
        const two: DatagramPacket = new DatagramPacket(data, 2, InetAddress.getLoopbackAddress(), b.getLocalPort());
        const four: DatagramPacket = new DatagramPacket(data, 4, InetAddress.getLoopbackAddress(), b.getLocalPort());

        // Assert
        expect(received.getLength()).toBe(4);
        expect(buffer[0]).toBe(2);
        expect(buffer[3]).toBe(5);
        expect(buffer[4]).toBe(99);
        expect(received.getAddress()!.isLoopbackAddress()).toBe(true);
        expect(received.getPort()).toBe(a.getLocalPort());

        // Action
        a.send(two);
        b.receive(received);

        // Assert
        expect(received.getLength()).toBe(2);

        // Action
        a.send(four);
        b.receive(received);

        // Assert
        expect(received.getLength()).toBe(4);

        // Action
        received.setLength(1);
        a.send(four);
        b.receive(received);

        // Assert
        expect(received.getLength()).toBe(1);

        // Action
        // The received packet goes back to its sender
        b.send(received);
        const answer: DatagramPacket = new DatagramPacket(buffer, 4);
        a.receive(answer);

        a.close();

        // Assert
        expect(answer.getLength()).toBe(1);
        expect(answer.getPort()).toBe(b.getLocalPort());

        // Clean up
        b.close();
    });

    it("wrongArguments", () => {
        // 1. Arrange
        const socket: DatagramSocket = new DatagramSocket();
        const data: Uint8Array = Uint8Array.of(0, 0);

        // Action / Assert
        expect(() => new DatagramSocket(70000)).toThrow(IllegalArgumentException);

        expect(() => new DatagramSocket(socket.getLocalPort())).toThrow(BindException);

        expect(() => new DatagramPacket(data, -1)).toThrow(IllegalArgumentException);

        expect(() => new DatagramPacket(data, 1, InetAddress.getLoopbackAddress(), 70000)).toThrow(
            IllegalArgumentException,
        );

        expect(() => socket.send(new DatagramPacket(data, 2))).toThrow(IllegalArgumentException);

        // Clean up
        socket.close();
    });

    it("closeEndsTheReceptions", async () => {
        // 1. Arrange
        const socket: DatagramSocket = new DatagramSocket();
        const first: Receiver = new Receiver(socket);
        const second: Receiver = new Receiver(socket);
        await Promise.all([first.ready, second.ready]);
        await new Promise((resolve) => setTimeout(resolve, 50));

        // Action
        socket.close();
        const data: Uint8Array = Uint8Array.of(0);
        const packet: DatagramPacket = new DatagramPacket(data, 1, InetAddress.getLoopbackAddress(), 9);

        // Assert
        expect(existsSync(fileURLToPath(socketModule)), "build @vitral/fs first").toBe(true);
        expect(await first.ended).toBe(true);
        expect(await second.ended).toBe(true);

        expect(socket.isClosed()).toBe(true);
        expect(socket.getLocalPort()).toBe(-1);

        // Action / Assert
        expect(() => socket.send(packet)).toThrow(SocketException);

        expect(() => socket.receive(packet)).toThrow(SocketException);

        // Clean up
        socket.close();
    });
});
