import { SocketOption } from "./SocketOption.js";

/**
Emulation of `java.net.StandardSocketOptions`, the option that
`DatagramChannel` needs.
*/
export class StandardSocketOptions {
    /** Datagrams may be sent to a broadcast address. */
    public static readonly SO_BROADCAST: SocketOption<boolean> = new SocketOption<boolean>("SO_BROADCAST");

    private constructor() {}
}
