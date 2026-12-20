import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { InetAddress } from "./InetAddress.js";

/**
Emulation of `java.net.InetSocketAddress`: a port of a host. It is immutable.

Deviation from Java: the host is always an IP address (the names are resolved
with `InetAddress.getByName`), so no address is unresolved, and there is no
`SocketAddress`, since it is the only type of address.
*/
export class InetSocketAddress {
    private readonly address: InetAddress;
    private readonly port: number;

    /**
    A port of the wildcard address, 0.0.0.0.
    @param port 0 for any free one
    @throws IllegalArgumentException if the port is not in 0..65535
    */
    public constructor(port: number);
    /** @throws IllegalArgumentException if the port is not in 0..65535 */
    public constructor(address: InetAddress, port: number);
    public constructor(addressOrPort: InetAddress | number, port?: number) {
        if (typeof addressOrPort === "number") {
            this.address = InetAddress.getByAddress([0, 0, 0, 0]);
            this.port = addressOrPort;
        } else {
            this.address = addressOrPort;
            this.port = port!;
        }
        if (this.port < 0 || this.port > 0xffff) {
            throw new IllegalArgumentException("port out of range:" + this.port);
        }
    }

    public getAddress(): InetAddress {
        return this.address;
    }

    public getPort(): number {
        return this.port;
    }

    public equals(other: InetSocketAddress): boolean {
        return this.port === other.port && this.address.equals(other.address);
    }
}
