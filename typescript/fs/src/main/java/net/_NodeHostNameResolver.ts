import { spawnSync, type SpawnSyncReturns } from "node:child_process";

import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { UnknownHostException } from "@vitral/base/java/net/UnknownHostException";

/**
Gives `InetAddress.getByName` the name service of the system (`getaddrinfo` in
the C++ port). Node only has it as an asynchronous operation and the Java
method is not, so another process waits for the answer.
*/
export class _NodeHostNameResolver {
    /** Writes the first IPv4 address of the host, or ends with 1 after writing the code of the error. */
    private static readonly PROGRAM: string =
        'require("node:dns").lookup(process.argv[1], { family: 4 }, (error, address) => {' +
        " process.stdout.write(error ? error.code : address); process.exitCode = error ? 1 : 0; });";

    private constructor() {}

    public static install(): void {
        InetAddress._setHostNameResolver(_NodeHostNameResolver.resolve);
    }

    /** @throws UnknownHostException if the host has no address */
    private static resolve(this: void, host: string): string {
        const result: SpawnSyncReturns<string> = spawnSync(
            process.execPath,
            ["-e", _NodeHostNameResolver.PROGRAM, "--", host],
            { encoding: "utf8", stdio: ["ignore", "pipe", "ignore"] },
        );
        if (result.status === 0) {
            return result.stdout;
        }
        const reason: string =
            result.stdout === "EAI_AGAIN" ? "Temporary failure in name resolution" : "Name or service not known";
        throw new UnknownHostException(host + ": " + reason);
    }
}
