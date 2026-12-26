import { Worker } from "node:worker_threads";
import { afterEach, describe, expect, it } from "vitest";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import { BindException } from "@vitral/base/java/net/BindException";
import { ConnectException } from "@vitral/base/java/net/ConnectException";
import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";
import { SocketTimeoutException } from "@vitral/base/java/net/SocketTimeoutException";
import { UnknownHostException } from "@vitral/base/java/net/UnknownHostException";
import { ServerSocket } from "../../../main/java/net/ServerSocket.js";
import { Socket } from "../../../main/java/net/Socket.js";

/*
Connections of this computer with itself, at a free port (ports of the C++
tests). The thread of the last case can not use the aliases of this test
runner, so it loads the compiled package (`npm run build` first, as
`npm run verify` does).
*/
const socketModule: URL = new URL("../../../../dist/java/net/Socket.js", import.meta.url);

const readerSource = `
const { workerData, parentPort } = require("node:worker_threads");
import(workerData.socketModule).then(({ Socket }) => {
    const input = new Socket(workerData.memory).getInputStream();
    parentPort.postMessage("ready");
    try {
        parentPort.postMessage(String(input.read()));
    } catch (exception) {
        parentPort.postMessage(exception.message);
    }
});
`;

const opened: { close(): void }[] = [];

function open<T extends { close(): void }>(socket: T): T {
    opened.push(socket);
    return socket;
}

function connect(server: ServerSocket): [Socket, Socket] {
    const client: Socket = open(new Socket("127.0.0.1", server.getLocalPort()));
    return [client, open(server.accept())];
}

function readFully(input: InputStream, length: number): Uint8Array {
    return input.readNBytes(length);
}

afterEach(() => {
    for (const socket of opened.splice(0)) socket.close();
});

describe("SocketTest", () => {
    it("bytesGoInBothDirections", () => {
        // 1. Arrange
        const [client, accepted] = connect(open(new ServerSocket(0)));

        // Action
        client.getOutputStream().write(200);
        client.getOutputStream().writeBytes(new TextEncoder().encode("xabc"), 1, 3);
        client.getOutputStream().flush();
        const first = accepted.getInputStream().read();
        const received = new TextDecoder().decode(readFully(accepted.getInputStream(), 3));
        accepted.getOutputStream().write(33);
        const answer = client.getInputStream().read();
        accepted.close();

        // Assert
        expect([first, received, answer]).toEqual([200, "abc", 33]);
        expect(client.getInputStream().read()).toBe(-1);
        expect(accepted.isClosed()).toBe(true);
    });

    // More than the queues of the threads have room for
    it("manyBytesArriveInOrder", async () => {
        // 1. Arrange
        const [client, accepted] = connect(open(new ServerSocket(0)));
        const bytes: Uint8Array = Uint8Array.from({ length: 300_001 }, (_, i) => (i * 7) % 251);

        // Action
        client.getOutputStream().writeBytes(bytes);
        client.shutdownOutput();
        await new Promise((resolve) => setTimeout(resolve, 20));
        const received: Uint8Array = accepted.getInputStream().readAllBytes();

        // Assert
        expect(Buffer.compare(received, bytes)).toBe(0);
    });

    it("aPortHasOneServer", () => {
        const first: ServerSocket = open(new ServerSocket(0));
        expect(() => new ServerSocket(first.getLocalPort())).toThrow(BindException);
    });

    it("withoutServerThereIsNoConnection", () => {
        // 1. Arrange
        const server: ServerSocket = new ServerSocket(0);
        const port: number = server.getLocalPort();
        server.close();

        // Action, Assert
        expect(() => new Socket("127.0.0.1", port)).toThrow(ConnectException);
        expect(() => new Socket("127.0.0.1", port)).toThrow("Connection refused");
        expect(() => new Socket("not a host name", port)).toThrow(UnknownHostException);
        expect(() => server.accept()).toThrow(SocketException);
    });

    it("given_theLoopbackAddress_when_itIsBound_then_onlyItAcceptsClients", () => {
        // 1. Arrange
        const server: ServerSocket = open(new ServerSocket(0, 4, InetAddress.getLoopbackAddress()));

        // Action
        const client: Socket = open(new Socket("127.0.0.1", server.getLocalPort()));

        // Assert
        expect(client.isConnected()).toBe(true);
        // Another address of this computer: a server on all of them accepts it
        expect(() => new Socket("127.0.0.2", server.getLocalPort())).toThrow(ConnectException);
    });

    it("given_aTimeLimit_when_nothingArrives_then_theWaitEndsAndTheSocketsWork", () => {
        // 1. Arrange
        const server: ServerSocket = open(new ServerSocket(0));
        server.setSoTimeout(20);

        // Action, Assert
        expect(() => server.accept()).toThrow(SocketTimeoutException);
        const [client, accepted] = connect(server);
        client.setSoTimeout(20);
        expect(() => client.getInputStream().read()).toThrow(SocketTimeoutException);
        accepted.getOutputStream().write(97);
        client.setSoTimeout(0);
        expect(client.getInputStream().read()).toBe(97);
    });

    it("given_aClosedOutput_when_theOtherSideReads_then_itFindsTheEndAndCanAnswer", () => {
        // 1. Arrange
        const [client, accepted] = connect(open(new ServerSocket(0)));

        // Action
        client.shutdownOutput();

        // Assert
        expect(accepted.getInputStream().read()).toBe(-1);
        accepted.getOutputStream().write(98);
        expect(client.getInputStream().read()).toBe(98);
        expect(() => client.getOutputStream().write(1)).toThrow(SocketException);
        const input: InputStream = client.getInputStream();
        client.shutdownInput();
        expect(input.read()).toBe(-1);
    });

    it("given_aClientThatIsGone_when_theServerWrites_then_anExceptionIsThrown", () => {
        // 1. Arrange
        const [client, accepted] = connect(open(new ServerSocket(0)));
        client.close();

        // Action, Assert
        expect(() => {
            for (let i = 0; i < 100_000; i++) accepted.getOutputStream().write(99);
        }).toThrow(SocketException);
    });

    it("closeEndsTheReadOfAnotherThread", async () => {
        // 1. Arrange
        const [client] = connect(open(new ServerSocket(0)));
        const reader: Worker = new Worker(readerSource, {
            eval: true,
            workerData: { socketModule: socketModule.href, memory: client.getSharedMemory() },
        });
        const messages: AsyncIterator<[string]> = (await import("node:events")).on(reader, "message") as never;
        await messages.next();

        // Action
        await new Promise((resolve) => setTimeout(resolve, 20));
        client.close();

        // Assert
        expect((await messages.next()).value[0]).toBe("Socket closed");
        await reader.terminate();
    });
});
