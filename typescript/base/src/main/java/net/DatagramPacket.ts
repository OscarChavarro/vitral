import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { InetAddress } from "./InetAddress.js";

/**
Emulation of `java.net.DatagramPacket`: the data of a datagram that is sent or
received with a `DatagramSocket`, and the host and port at the other end.

As in Java, the packet refers to the buffer it is given: it does not copy it.

Deviation from Java: the methods are not synchronized.
*/
export class DatagramPacket {
    private buffer: Uint8Array = new Uint8Array(0);
    private offset = 0;
    /** Length of the data, and the most that a reception may store. */
    private length = 0;
    private bufferLength = 0;
    private address: InetAddress | null = null;
    private port = 0;

    /**
    A packet to receive datagrams of up to `length` bytes.
    @throws IllegalArgumentException if the length or offset are negative or
    do not fit in the buffer
    */
    public constructor(buffer: Uint8Array, length: number);
    public constructor(buffer: Uint8Array, offset: number, length: number);
    /**
    A packet to send `length` bytes to a port of a host.
    @throws IllegalArgumentException if the length or offset are negative or
    do not fit in the buffer, or the port is not in 0..65535
    */
    public constructor(buffer: Uint8Array, length: number, address: InetAddress, port: number);
    public constructor(buffer: Uint8Array, offset: number, length: number, address: InetAddress, port: number);
    public constructor(
        buffer: Uint8Array,
        offsetOrLength: number,
        lengthOrAddress?: number | InetAddress,
        addressOrPort?: InetAddress | number,
        port?: number,
    ) {
        if (typeof lengthOrAddress === "number") {
            this.setData(buffer, offsetOrLength, lengthOrAddress);
            if (addressOrPort !== undefined) {
                this.setAddress(addressOrPort as InetAddress);
                this.setPort(port!);
            }
            return;
        }
        this.setData(buffer, 0, offsetOrLength);
        if (lengthOrAddress !== undefined) {
            this.setAddress(lengthOrAddress);
            this.setPort(addressOrPort as number);
        }
    }

    /**
    @return the host that sent the received datagram, or the destination;
    null if there is none
    */
    public getAddress(): InetAddress | null {
        return this.address;
    }

    public getPort(): number {
        return this.port;
    }

    public getData(): Uint8Array {
        return this.buffer;
    }

    public getOffset(): number {
        return this.offset;
    }

    /** @return the length of the received data, or of the data to send */
    public getLength(): number {
        return this.length;
    }

    public setAddress(address: InetAddress): void {
        this.address = address;
    }

    public setPort(port: number): void {
        if (port < 0 || port > 0xffff) {
            throw new IllegalArgumentException("Port out of range:" + port);
        }
        this.port = port;
    }

    public setData(buffer: Uint8Array, offset: number, length: number): void {
        if (offset < 0 || length < 0 || offset + length > buffer.length) {
            throw new IllegalArgumentException("illegal length or offset");
        }
        this.buffer = buffer;
        this.offset = offset;
        this.length = length;
        this.bufferLength = length;
    }

    public setLength(length: number): void {
        if (length < 0 || this.offset + length > this.buffer.length) {
            throw new IllegalArgumentException("illegal length");
        }
        this.length = length;
        this.bufferLength = length;
    }

    /**
    Internal to `DatagramSocket` (package-private in the JDK): the most that a
    reception may store.
    */
    public _getBufferLength(): number {
        return this.bufferLength;
    }

    /**
    Internal to `DatagramSocket` (package-private in the JDK): the result of a
    reception, that does not change the most that the next one may store.
    */
    public _setReceived(length: number, address: InetAddress, port: number): void {
        this.length = length;
        this.address = address;
        this.port = port;
    }
}
