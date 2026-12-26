/**
Internal: the name service of the system, that `InetAddress` needs and this
platform-neutral package does not have.
*/
export interface _HostNameService {
    /**
    @return the first IPv4 address of a host, as text
    @throws UnknownHostException if it has none
    */
    findAddress(host: string): string;

    /** @return the name of the host that has an IPv4 address, or null if no name has it */
    findName(address: string): string | null;

    /** @return the name of this machine */
    getLocalHostName(): string;
}
