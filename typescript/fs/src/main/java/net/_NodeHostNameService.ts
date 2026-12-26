import { spawnSync, type SpawnSyncReturns } from "node:child_process";
import { hostname } from "node:os";

import type { _HostNameService } from "@vitral/base/java/net/_HostNameService";
import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { UnknownHostException } from "@vitral/base/java/net/UnknownHostException";

/**
Gives `InetAddress` the name service of the system (`getaddrinfo` and
`getnameinfo` in the C++ port). Node only has it as asynchronous operations and
the Java methods are not, so another process waits for the answer.
*/
export class _NodeHostNameService implements _HostNameService {
    /** Writes the first IPv4 address of the host, or ends with 1 after writing the code of the error. */
    private static readonly ADDRESS_PROGRAM: string =
        'require("node:dns").lookup(process.argv[1], { family: 4 }, (error, address) => {' +
        " process.stdout.write(error ? error.code : address); process.exitCode = error ? 1 : 0; });";

    /**
    Writes the name of the host that has the address. As Java: who manages the
    names of an address may give the name of the host of another one, so it
    ends with 1 if the name does not have the address.
    */
    private static readonly NAME_PROGRAM: string =
        'const dns = require("node:dns"); const address = process.argv[1]; process.exitCode = 1;' +
        " dns.lookupService(address, 0, (error, name) => {" +
        " if (!error) dns.lookup(name, { family: 4, all: true }, (failure, found) => {" +
        " if (!failure && found.some((entry) => entry.address === address)) {" +
        " process.stdout.write(name); process.exitCode = 0; } }); });";

    private constructor() {}

    public static install(): void {
        InetAddress._setHostNameService(new _NodeHostNameService());
    }

    private static run(program: string, argument: string): SpawnSyncReturns<string> {
        return spawnSync(process.execPath, ["-e", program, "--", argument], {
            encoding: "utf8",
            stdio: ["ignore", "pipe", "ignore"],
        });
    }

    /** @throws UnknownHostException if the host has no address */
    public findAddress(host: string): string {
        const result: SpawnSyncReturns<string> = _NodeHostNameService.run(_NodeHostNameService.ADDRESS_PROGRAM, host);
        if (result.status === 0) {
            return result.stdout;
        }
        const reason: string =
            result.stdout === "EAI_AGAIN" ? "Temporary failure in name resolution" : "Name or service not known";
        throw new UnknownHostException(host + ": " + reason);
    }

    public findName(address: string): string | null {
        const result: SpawnSyncReturns<string> = _NodeHostNameService.run(_NodeHostNameService.NAME_PROGRAM, address);
        return result.status === 0 ? result.stdout : null;
    }

    public getLocalHostName(): string {
        return hostname();
    }
}
