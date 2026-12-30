import { WebSocket, type Listener as WebSocketListener } from "../../../../java/net/http/WebSocket.js";
import { Double } from "../../../../java/lang/Double.js";
import { Pattern } from "../../../../java/util/regex/Pattern.js";
import { Quaterniond } from "../../mathCore/linealAlgebra/Quaterniond.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { TangibleInterfaceEvent } from "./TangibleInterfaceEvent.js";
import type { TangibleInterfaceListener } from "./TangibleInterfaceListener.js";

/** WebSocket frame listener; exposed as the TypeScript counterpart of Java's nested class. */
export class FrameListener implements Partial<WebSocketListener> {
    private incomingMessage = "";

    public constructor(
        private readonly onMessage: (message: string) => void,
        private readonly onFailure: (event: Event) => void,
        private readonly onConnected?: () => void,
        private readonly onDisconnected?: (reason: string) => void,
    ) {}
    /// BORROW: `_socketRef`: valid during the call
    onOpen(_socketRef: WebSocket): void {
        this.onConnected?.();
    }
    /// BORROW: `_socketRef`: valid during the call
    public onText(_socketRef: WebSocket, data: string, last = true): void {
        this.incomingMessage += data;
        if (last) {
            const message = this.incomingMessage;
            this.incomingMessage = "";
            this.onMessage(message);
        }
    }
    /// BORROW: `_socketRef`: valid during the call
    public onError(_socketRef: WebSocket, event: Event): void {
        this.onFailure(event);
    }
    /// BORROW: `_socketRef`: valid during the call
    public onClose(_socketRef: WebSocket, _code: number, reason: string): void {
        this.onDisconnected?.(reason);
    }
}

/** Browser WebSocket client for marker-tracking pose streams. */
export class TangibleInterfaceNetworkClient {
    private static readonly GROUP_PATTERN = Pattern.compile("\\{[^{}]*\\}");
    private static readonly LABEL_PATTERN = Pattern.compile('"label"\\s*:\\s*"([^"]*)"');
    private static readonly POSITION_PATTERN = Pattern.compile('"position"\\s*:\\s*\\[([^\\]]*)\\]');
    private static readonly QUATERNION_PATTERN = Pattern.compile('"quaternion"\\s*:\\s*\\[([^\\]]*)\\]');
    public static readonly FrameListener = FrameListener;
    /// BORROW: listeners of the application; they must live until removed or until `disconnect`
    private readonly listeners: TangibleInterfaceListener[] = [];
    /// OWN: part of this object until `TangibleInterfaceNetworkClient.disconnect`
    private webSocket: WebSocket | null = null;
    public constructor(private readonly serviceUrl: string) {}

    /// BORROW: `listenerRef`: listener of the application, kept in `listeners`; must live until removed or until
    /// `disconnect`
    public addListener(listenerRef: TangibleInterfaceListener | null): void {
        if (listenerRef !== null) this.listeners.push(listenerRef);
    }
    /// BORROW: `listenerRef`: valid during the call
    public removeListener(listenerRef: TangibleInterfaceListener): void {
        const index = this.listeners.indexOf(listenerRef);
        if (index >= 0) this.listeners.splice(index, 1);
    }
    /**
     * Starts WebSocket connection setup. The optional callback mirrors Java's
     * handshake notification and runs on the browser event loop.
     */
    public run(connectionListener?: (connected: boolean) => void): void {
        this.disconnect();
        this.connectAndListen(connectionListener);
    }
    public disconnect(): void {
        /// BORROW: attribute `webSocket`; valid in this function
        const socketRef = this.webSocket;
        this.webSocket = null;
        socketRef?.sendClose(1000, "Client disconnect");
    }

    private connectAndListen(connectionListener?: (connected: boolean) => void): void {
        let handshakePending = true;
        const failHandshake = (message: string): void => {
            if (!handshakePending) return;
            handshakePending = false;
            console.log(`Tangible interface server not found at ${this.serviceUrl}: ${message}`);
            connectionListener?.(false);
        };
        const reportConnectionError = (message: string): void => {
            console.log(`Tangible interface connection error on ${this.serviceUrl}: ${message}`);
        };
        try {
            /// OWN: kept in attribute `webSocket`
            const socket = new WebSocket(
                this.serviceUrl,
                new FrameListener(
                    (message) => {
                        if (this.webSocket !== socket) return;
                        try {
                            this.processMessage(message);
                        } catch (error) {
                            reportConnectionError(error instanceof Error ? error.message : String(error));
                            if (this.webSocket === socket) {
                                this.webSocket = null;
                                socket.sendClose();
                            }
                        }
                    },
                    (event) => {
                        if (this.webSocket !== socket) return;
                        const message =
                            typeof ErrorEvent !== "undefined" && event instanceof ErrorEvent && event.message
                                ? event.message
                                : event.type;
                        if (handshakePending) failHandshake(message);
                        else reportConnectionError(message);
                    },
                    () => {
                        if (this.webSocket !== socket || !handshakePending) return;
                        handshakePending = false;
                        connectionListener?.(true);
                    },
                    (reason) => {
                        if (this.webSocket !== socket) return;
                        this.webSocket = null;
                        failHandshake(reason || "Connection closed");
                    },
                ),
            );
            this.webSocket = socket;
        } catch (error) {
            failHandshake(error instanceof Error ? error.message : String(error));
        }
    }

    private processMessage(message: string): void {
        const groupMatcher = TangibleInterfaceNetworkClient.GROUP_PATTERN.matcher(message);

        while (groupMatcher.find()) {
            const event = this.parseEvent(groupMatcher.group()!);
            if (event !== null) {
                this.notifyListeners(event);
            }
        }
    }
    private parseEvent(group: string): TangibleInterfaceEvent | null {
        const label = this.extractString(TangibleInterfaceNetworkClient.LABEL_PATTERN, group);
        const position = this.extractNumbers(TangibleInterfaceNetworkClient.POSITION_PATTERN, group, 3);
        const rotation = this.extractNumbers(TangibleInterfaceNetworkClient.QUATERNION_PATTERN, group, 4);
        if (label === null || position === null || rotation === null) return null;
        return new TangibleInterfaceEvent(
            label,
            new Vector3Dd(position[0]!, position[1]!, position[2]!),
            new Quaterniond(new Vector3Dd(rotation[1]!, rotation[2]!, rotation[3]!), rotation[0]!),
        );
    }

    private extractString(pattern: Pattern, text: string): string | null {
        const matcher = pattern.matcher(text);

        if (!matcher.find()) {
            return null;
        }

        return matcher.group(1);
    }

    private extractNumbers(pattern: Pattern, text: string, count: number): number[] | null {
        const matcher = pattern.matcher(text);

        if (!matcher.find()) {
            return null;
        }

        // Java's String.split(",")
        const tokens: string[] = Pattern.compile(",").split(matcher.group(1)!);
        if (tokens.length !== count) {
            return null;
        }

        const values: number[] = new Array<number>(count);
        for (let i = 0; i < count; i++) {
            // Double.parseDouble applies Java's String.trim
            values[i] = Double.parseDouble(tokens[i]!);
        }

        return values;
    }
    private notifyListeners(event: TangibleInterfaceEvent): void {
        /// BORROW: element of `[...listeners]`; valid in this function
        for (const listenerRef of [...this.listeners]) listenerRef.tangibleInterfaceEventReceived(event);
    }
}
