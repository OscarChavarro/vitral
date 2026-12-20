import { Worker } from "node:worker_threads";
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { UnsupportedOperationException } from "@vitral/base/java/lang/UnsupportedOperationException";
import { BindException } from "@vitral/base/java/net/BindException";
import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { InetSocketAddress } from "@vitral/base/java/net/InetSocketAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";
import { SocketOption } from "@vitral/base/java/net/SocketOption";
import { StandardSocketOptions } from "@vitral/base/java/net/StandardSocketOptions";
import { ByteBuffer } from "@vitral/base/java/nio/ByteBuffer";
import { AlreadyBoundException } from "@vitral/base/java/nio/channels/AlreadyBoundException";
import { AsynchronousCloseException } from "@vitral/base/java/nio/channels/AsynchronousCloseException";
import { ClosedChannelException } from "@vitral/base/java/nio/channels/ClosedChannelException";
import { DatagramChannel } from "../../../../main/java/nio/channels/DatagramChannel.js";

/*
The thread of closeEndsTheOperationThatWaits can not use the aliases of this
test runner, so it loads the compiled packages (`npm run build` first, as
`npm run verify` does).
*/
const channelModule: URL = new URL("../../../../../dist/java/nio/channels/DatagramChannel.js", import.meta.url);

const bufferModule: URL = new URL("../../../../../../base/dist/java/nio/ByteBuffer.js", import.meta.url);

const receiverSource = `
const { workerData, parentPort } = require("node:worker_threads");
(async () => {
    const { DatagramChannel } = await import(workerData.channelModule);
    const { ByteBuffer } = await import(workerData.bufferModule);
    const channel = DatagramChannel.open(workerData.memory);
    parentPort.postMessage("ready");
    let ended = "";
    try {
        channel.receive(ByteBuffer.allocate(1));
    } catch (exception) {
        ended = exception.name;
    }
    parentPort.postMessage(ended);
})().catch((error) => { throw error; });
`;

const openLocal = (): DatagramChannel =>
    DatagramChannel.open().bind(new InetSocketAddress(InetAddress.getLoopbackAddress(), 0));

const nextMessage = (worker: Worker): Promise<unknown> =>
    new Promise((resolve, reject) => {
        worker.once("message", resolve);
        worker.once("error", reject);
    });

describe("DatagramChannelTest", () => {
    it("datagramsGoFromOneChannelToAnother", () => {
        // 1. Arrange
        const sender: DatagramChannel = openLocal();
        const receiver: DatagramChannel = openLocal();
        const source: ByteBuffer = ByteBuffer.wrap(Uint8Array.of(1, 2, 3, 4));
        const destination: ByteBuffer = ByteBuffer.allocate(8);
        source.position(1);

        // Action
        const sent: number = sender.send(source, receiver.getLocalAddress()!);
        const origin: InetSocketAddress | null = receiver.receive(destination);

        // Assert
        expect(sent).toBe(3);
        expect(source.hasRemaining()).toBe(false);
        expect(destination.position()).toBe(3);
        expect([...destination.array()]).toEqual([2, 3, 4, 0, 0, 0, 0, 0]);
        expect(origin!.equals(sender.getLocalAddress()!)).toBe(true);
        expect(origin!.getAddress().isLoopbackAddress()).toBe(true);

        sender.close();
        receiver.close();
    });

    it("theRestOfALongDatagramIsLost", () => {
        // 1. Arrange
        const channel: DatagramChannel = openLocal();
        const address: InetSocketAddress = channel.getLocalAddress()!;
        const destination: ByteBuffer = ByteBuffer.allocate(2);

        // Action
        channel.send(ByteBuffer.wrap(Uint8Array.of(1, 2, 3, 4)), address);
        const first: InetSocketAddress | null = channel.receive(destination);
        channel.send(ByteBuffer.wrap(Uint8Array.of(5)), address);
        // It is also lost when the buffer is full
        const lost: InetSocketAddress | null = channel.receive(destination);
        channel.configureBlocking(false);
        destination.clear();
        const last: InetSocketAddress | null = channel.receive(destination);

        // Assert
        expect(first).not.toBeNull();
        expect(lost).not.toBeNull();
        expect([...destination.array()]).toEqual([1, 2]);
        expect(last).toBeNull();
        expect(destination.position()).toBe(0);

        channel.close();
    });

    it("theFirstOperationBindsTheChannel", () => {
        // 1. Arrange
        const channel: DatagramChannel = DatagramChannel.open();

        // Assert
        expect(channel.isBlocking()).toBe(true);
        expect(channel.getLocalAddress()).toBeNull();

        // Action
        channel.configureBlocking(false);
        const sender: InetSocketAddress | null = channel.receive(ByteBuffer.allocate(2));
        const local: InetSocketAddress = channel.getLocalAddress()!;

        // Assert
        expect(sender).toBeNull();
        expect(local.getAddress().isAnyLocalAddress()).toBe(true);
        expect(local.getPort()).toBeGreaterThan(0);
        expect(() => channel.bind(null)).toThrow(AlreadyBoundException);

        channel.close();
    });

    it("aPortHasOneChannel", () => {
        // 1. Arrange
        const first: DatagramChannel = openLocal();
        const second: DatagramChannel = DatagramChannel.open();

        // Action / Assert
        expect(() => second.bind(first.getLocalAddress())).toThrow(BindException);
        expect(() => new InetSocketAddress(65536)).toThrow(IllegalArgumentException);

        // Action
        // The channel is still usable
        second.bind(null);

        // Assert
        expect(second.getLocalAddress()!.getPort()).toBeGreaterThan(0);

        first.close();
        second.close();
    });

    it("broadcastNeedsItsOption", () => {
        // 1. Arrange
        const channel: DatagramChannel = openLocal();
        const everybody: InetSocketAddress = new InetSocketAddress(InetAddress.getByName("255.255.255.255"), 9);
        const source: ByteBuffer = ByteBuffer.allocate(1);
        const other: SocketOption<boolean> = new SocketOption<boolean>("SO_BROADCAST");

        // Action / Assert
        expect(() => channel.send(source, everybody)).toThrow(SocketException);
        expect(source.remaining()).toBe(1);
        expect(() => channel.setOption(StandardSocketOptions.SO_BROADCAST, true)).not.toThrow();
        expect(() => channel.setOption(other, true)).toThrow(UnsupportedOperationException);
        expect(() => channel.send(source, new InetSocketAddress(0))).toThrow("Can't send to port 0");

        channel.close();
    });

    it("closeEndsTheOperationThatWaits", async () => {
        // 1. Arrange
        const channel: DatagramChannel = openLocal();
        const receiver: Worker = new Worker(receiverSource, {
            eval: true,
            workerData: {
                channelModule: channelModule.href,
                bufferModule: bufferModule.href,
                memory: channel.getSharedMemory(),
            },
        });
        await nextMessage(receiver);
        const ended: Promise<unknown> = nextMessage(receiver);
        await new Promise((resolve) => setTimeout(resolve, 50));

        // Action
        channel.close();

        // Assert
        expect(await ended).toBe("AsynchronousCloseException");
        expect(channel.isOpen()).toBe(false);
        expect(() => channel.getLocalAddress()).toThrow(ClosedChannelException);
        expect(() => channel.receive(ByteBuffer.allocate(1))).toThrow(AsynchronousCloseException);
        expect(() => channel.close()).not.toThrow();
    });
});
