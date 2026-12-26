import type { _HostNameService } from "./_HostNameService.js";
import { UnknownHostException } from "./UnknownHostException.js";

/**
Emulation of `java.net.InetAddress`: the IP address of a host. It is
immutable.

Deviation from Java: only IPv4 addresses (`java.net.Inet4Address`), and what
the name service answers is not kept: `getLocalHost` asks every time, and
`getHostName` too when the address was not made with a name. This
platform-neutral package does not have the name service of the system:
`@vitral/fs` installs it when it is loaded. Without it, only the numeric
addresses and "localhost" are known, and this machine is "localhost".
*/
export class InetAddress {
    private static hostNameService: _HostNameService | null = null;

    /** In network byte order. */
    private readonly address: Uint8Array;

    /** The name that the address was made with, or null. */
    private readonly hostName: string | null;

    private constructor(address: ArrayLike<number>, hostName: string | null) {
        this.address = Uint8Array.from(address);
        this.hostName = hostName;
    }

    /**
    @param addressRef the 4 bytes of the address, in network byte order
    @throws UnknownHostException if the length is another one
    */
    /// BORROW: `addressRef`: valid during the call
    public static getByAddress(addressRef: ArrayLike<number>): InetAddress {
        if (addressRef.length !== 4) {
            throw new UnknownHostException("addr is of illegal length");
        }
        return new InetAddress(addressRef, null);
    }

    /**
    @param host name of a host, or its address ("127.0.0.1"); as in Java, an
    empty one is the loopback address
    @return its first address
    @throws UnknownHostException if it has no address
    */
    public static getByName(host: string): InetAddress {
        if (host.length === 0) {
            return InetAddress.getLoopbackAddress();
        }
        const numeric: InetAddress | null = InetAddress.parseNumericAddress(host);
        if (numeric !== null) {
            return numeric;
        }
        if (InetAddress.hostNameService !== null) {
            const found: InetAddress | null = InetAddress.parseNumericAddress(
                InetAddress.hostNameService.findAddress(host),
            );
            if (found !== null) {
                // An address in numbers ("127.1") is not a name
                return /^[\d.]+$/u.test(host) ? found : new InetAddress(found.address, host);
            }
        } else if (host.toLowerCase() === "localhost") {
            return new InetAddress(InetAddress.getLoopbackAddress().address, host);
        }
        throw new UnknownHostException(host + ": Name or service not known");
    }

    /**
    Internal to the packages that have access to the name service of the
    system.
    */
    public static _setHostNameService(service: _HostNameService | null): void {
        InetAddress.hostNameService = service;
    }

    /**
    @return the address of this machine: the one of its name in the system
    @throws UnknownHostException if that name has no address
    */
    public static getLocalHost(): InetAddress {
        const local: string = InetAddress.hostNameService?.getLocalHostName() ?? "localhost";
        if (local === "localhost") {
            return InetAddress.getLoopbackAddress();
        }
        try {
            return InetAddress.getByName(local);
        } catch (exception) {
            if (exception instanceof UnknownHostException) {
                throw new UnknownHostException(local + ": " + exception.message, exception);
            }
            throw exception;
        }
    }

    /** @return localhost, 127.0.0.1 */
    public static getLoopbackAddress(): InetAddress {
        return new InetAddress([127, 0, 0, 1], "localhost");
    }

    /** @return the address, or null if the text is not of the form a.b.c.d */
    private static parseNumericAddress(host: string): InetAddress | null {
        const parts: RegExpExecArray | null = /^(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})$/u.exec(host);
        if (parts === null) {
            return null;
        }
        const bytes: number[] = parts.slice(1).map((part: string): number => globalThis.Number(part));
        return bytes.every((byte: number): boolean => byte <= 255) ? InetAddress.getByAddress(bytes) : null;
    }

    /** @return a copy of the 4 bytes of the address, in network byte order */
    /// OWN (return): new copy of the address; the caller owns it
    public getAddress(): Uint8Array {
        return this.address.slice();
    }

    /**
    @return the name that this address was made with (`getByName`,
    `getLocalHost`, `getLoopbackAddress`). Without one, the name service is
    asked for it, which may take time; if it does not know, or the name it
    gives does not have this address, the address as text
    */
    public getHostName(): string {
        if (this.hostName !== null) {
            return this.hostName;
        }
        if (InetAddress.hostNameService === null) {
            return this.equals(InetAddress.getLoopbackAddress()) ? "localhost" : this.getHostAddress();
        }
        return InetAddress.hostNameService.findName(this.getHostAddress()) ?? this.getHostAddress();
    }

    /** @return the address as text, "127.0.0.1" */
    public getHostAddress(): string {
        return this.address.join(".");
    }

    /** @return true for 0.0.0.0 */
    public isAnyLocalAddress(): boolean {
        return this.hashCode() === 0;
    }

    /** @return true for 127.x.x.x */
    public isLoopbackAddress(): boolean {
        return this.address[0] === 127;
    }

    /** @return true for the private networks: 10.x.x.x, 172.16.x.x to 172.31.x.x and 192.168.x.x */
    public isSiteLocalAddress(): boolean {
        const first: number = this.address[0]!;
        const second: number = this.address[1]!;
        return first === 10 || (first === 172 && (second & 0xf0) === 16) || (first === 192 && second === 168);
    }

    public equals(other: InetAddress): boolean {
        return this.hashCode() === other.hashCode();
    }

    /** @return the address as an integer, as `java.net.Inet4Address` */
    public hashCode(): number {
        return (this.address[0]! << 24) | (this.address[1]! << 16) | (this.address[2]! << 8) | this.address[3]!;
    }
}
