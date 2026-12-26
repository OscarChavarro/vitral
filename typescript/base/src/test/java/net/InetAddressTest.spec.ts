import { describe, expect, it } from "vitest";
import { InetAddress } from "../../../main/java/net/InetAddress.js";

/* Without `@vitral/fs`, that installs the name service of the system. */
describe("InetAddressTest", () => {
    it("namesWithoutTheNameServiceOfTheSystem", () => {
        // Action
        const local: InetAddress = InetAddress.getLocalHost();

        // Assert
        expect(local.getHostName()).toBe("localhost");
        expect(local.getHostAddress()).toBe("127.0.0.1");
        expect(InetAddress.getByName("LocalHost").getHostName()).toBe("LocalHost");
        expect(InetAddress.getByName("127.0.0.1").getHostName()).toBe("localhost");
        expect(InetAddress.getByName("10.1.2.3").getHostName()).toBe("10.1.2.3");
    });
});
