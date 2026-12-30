import { createHash } from "node:crypto";
import * as net from "node:net";
import { afterEach, describe, expect, it, vi } from "vitest";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { TangibleInterfaceEvent } from "@vitral/base/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent";
import { TangibleInterfaceNetworkClient } from "@vitral/base/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClient";
import type { TangibleInterfaceListener } from "@vitral/base/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceListener";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClientTest.java`.
The client against a websocket server of the test, on the loopback
interface, that sends the frames given and then reads the first frame of the
client: the server tells the opcode of that frame (8 for a close one), or -1
when the client ends the connection without sending one. A pose with an
invalid number ends the stream as in Java, but with a close frame: a
WebSocket of the platform can only end its connection that way.
*/
describe("TangibleInterfaceNetworkClientTest", () => {
    const TIMEOUT_MS = 10000;

    afterEach(() => {
        vi.restoreAllMocks();
    });

    class WebSocketServer {
        private readonly server: net.Server;
        public readonly clientOpcode: Promise<number>;
        public readonly listening: Promise<void>;

        public constructor(frames: Buffer[]) {
            let report: (opcode: number) => void = () => {};
            this.clientOpcode = new Promise<number>((resolve) => (report = resolve));
            this.server = net.createServer((socket) => {
                let request = "";
                let upgraded = false;
                socket.on("data", (data: Buffer) => {
                    if (upgraded) {
                        report(data[0]! & 0x0f);
                        socket.end();
                        return;
                    }
                    request += data.toString("latin1");
                    if (!request.includes("\r\n\r\n")) return;
                    upgraded = true;
                    const key = /sec-websocket-key:\s*(\S+)/i.exec(request)![1]!;
                    const accept = createHash("sha1")
                        .update(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11")
                        .digest("base64");
                    socket.write(
                        "HTTP/1.1 101 Switching Protocols\r\n" +
                            "Upgrade: websocket\r\nConnection: Upgrade\r\n" +
                            "Sec-WebSocket-Accept: " +
                            accept +
                            "\r\n\r\n",
                    );
                    for (const frame of frames) socket.write(frame);
                });
                socket.on("close", () => report(-1));
                socket.on("error", () => report(-1));
            });
            this.listening = new Promise<void>((resolve) => this.server.listen(0, "127.0.0.1", resolve));
        }

        public url(): string {
            return "ws://127.0.0.1:" + (this.server.address() as net.AddressInfo).port + "/v1/values";
        }

        public close(): void {
            this.server.close();
        }
    }

    /// A frame of the server (not masked) of less than 126 bytes
    function frame(last: boolean, opcode: number, text: string): Buffer {
        const payload = Buffer.from(text, "utf8");
        return Buffer.concat([Buffer.from([(last ? 0x80 : 0) | opcode, payload.length]), payload]);
    }

    function pose(label: string, position: string, quaternion: string): string {
        return '{"label":"' + label + '","position":[' + position + '],"quaternion":[' + quaternion + "]}";
    }

    /// The events, as they arrive, each one awaited until a timeout
    function eventQueue(): { listener: TangibleInterfaceListener; next(): Promise<TangibleInterfaceEvent> } {
        const arrived: TangibleInterfaceEvent[] = [];
        const waiting: ((event: TangibleInterfaceEvent) => void)[] = [];
        return {
            listener: {
                tangibleInterfaceEventReceived: (event) => {
                    const resolve = waiting.shift();
                    if (resolve !== undefined) resolve(event);
                    else arrived.push(event);
                },
            },
            next: () =>
                arrived.length > 0
                    ? Promise.resolve(arrived.shift()!)
                    : new Promise<TangibleInterfaceEvent>((resolve, reject) => {
                          waiting.push(resolve);
                          setTimeout(() => reject(new Error("No event")), TIMEOUT_MS);
                      }),
        };
    }

    it("given_serverStreamingPoses_when_listening_then_notifiesAnEventByMarkerGroup", async () => {
        // 1. Arrange
        // A message in two frames, with a group without position and one
        // with a missing coordinate, that are skipped
        const message =
            "[" +
            pose("one", "1,2,3", "1,0,0,0") +
            "," +
            '{"label":"none"},' +
            pose("short", "1,2", "1,0,0,0") +
            "," +
            pose("two", "4, 5, 6", "0,0,1,0") +
            "]";
        const half = Math.floor(message.length / 2);
        const server = new WebSocketServer([
            frame(false, 1, message.substring(0, half)),
            frame(true, 0, message.substring(half)),
            frame(true, 1, "[" + pose("three", "7,8,9", "1,0,0,0") + "]"),
        ]);
        await server.listening;
        const events = eventQueue();
        const removedEvents: TangibleInterfaceEvent[] = [];
        const removed: TangibleInterfaceListener = { tangibleInterfaceEventReceived: (e) => removedEvents.push(e) };
        const client = new TangibleInterfaceNetworkClient(server.url());
        client.addListener(events.listener);
        client.addListener(null);
        client.addListener(removed);
        client.removeListener(removed);
        const connected = new Promise<boolean>((resolve) => client.run(resolve));

        try {
            // Action
            const one = await events.next();
            const two = await events.next();
            const three = await events.next();
            // The events may arrive before the connection is reported
            const isConnected = await connected;
            client.disconnect();

            // Assert
            expect(isConnected).toBe(true);
            expect(one.getId()).toBe("one");
            expect(one.getPosition().equals(new Vector3Dd(1, 2, 3))).toBe(true);
            expect(two.getId()).toBe("two");
            expect(two.getPosition().equals(new Vector3Dd(4, 5, 6))).toBe(true);
            // The quaternions are given as [w, x, y, z]
            expect(
                two
                    .getRotation()
                    .direction()
                    .equals(new Vector3Dd(0, 1, 0)),
            ).toBe(true);
            expect(two.getRotation().magnitude()).toBe(0);
            expect(three.getId()).toBe("three");
            expect(await server.clientOpcode).toBe(8);
            expect(removedEvents).toEqual([]);
        } finally {
            server.close();
        }
    });

    it("given_poseWithAnInvalidNumber_when_listening_then_theStreamEnds", async () => {
        // 1. Arrange
        vi.spyOn(console, "log").mockImplementation(() => {});
        const server = new WebSocketServer([
            frame(true, 1, "[" + pose("bad", "1,x,3", "1,0,0,0") + "]"),
            frame(true, 1, "[" + pose("good", "1,2,3", "1,0,0,0") + "]"),
        ]);
        await server.listening;
        const received: TangibleInterfaceEvent[] = [];
        const client = new TangibleInterfaceNetworkClient(server.url());
        client.addListener({ tangibleInterfaceEventReceived: (e) => received.push(e) });

        try {
            // Action
            client.run();
            const opcode = await server.clientOpcode;

            // Assert
            expect(opcode).toBe(8);
            expect(received).toEqual([]);
        } finally {
            server.close();
        }
    });

    it("given_serverThatIsNotRunning_when_connecting_then_reportsTheFailure", async () => {
        // 1. Arrange
        vi.spyOn(console, "log").mockImplementation(() => {});
        const probe = net.createServer();
        await new Promise<void>((resolve) => probe.listen(0, "127.0.0.1", resolve));
        const port = (probe.address() as net.AddressInfo).port;
        await new Promise<void>((resolve) => probe.close(() => resolve()));
        const client = new TangibleInterfaceNetworkClient("ws://127.0.0.1:" + port + "/v1/values");

        // Action
        const connected = new Promise<boolean>((resolve) => client.run(resolve));
        const isConnected = await connected;
        client.disconnect();

        // Assert
        expect(isConnected).toBe(false);
    });
});
