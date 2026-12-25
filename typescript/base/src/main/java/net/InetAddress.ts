import { UnknownHostException } from "./UnknownHostException.js";

/**
Emulation of `java.net.InetAddress`: the IP address of a host. It is
immutable.

Deviation from Java: only IPv4 addresses (`java.net.Inet4Address`), and the
name of the host is not kept. Finding the address of a name needs the name
service of the system, which this platform-neutral package does not have:
`@vitral/fs` installs it when it is loaded. Without it, only the numeric
addresses and "localhost" are known.
*/
export class InetAddress {
    /** Gives the address of a host name as text, or throws UnknownHostException. */
    private static hostNameResolver: ((host: string) => string) | null = null;

    /** In network byte order. */
    private readonly address: Uint8Array;

    private constructor(a: number, b: number, c: number, d: number) {
        this.address = Uint8Array.of(a, b, c, d);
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
        return new InetAddress(addressRef[0]!, addressRef[1]!, addressRef[2]!, addressRef[3]!);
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
        if (InetAddress.hostNameResolver !== null) {
            const resolved: InetAddress | null = InetAddress.parseNumericAddress(InetAddress.hostNameResolver(host));
            if (resolved !== null) {
                return resolved;
            }
        } else if (host.toLowerCase() === "localhost") {
            return InetAddress.getLoopbackAddress();
        }
        throw new UnknownHostException(host + ": Name or service not known");
    }

    /**
    Internal to the packages that have access to the name service of the
    system.
    */
    public static _setHostNameResolver(resolver: ((host: string) => string) | null): void {
        InetAddress.hostNameResolver = resolver;
    }

    /** @return 127.0.0.1 */
    public static getLoopbackAddress(): InetAddress {
        return new InetAddress(127, 0, 0, 1);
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
