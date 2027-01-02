import assert from "node:assert/strict";
import { test } from "node:test";
import proxy from "../proxy.conf.mjs";

const isPassed = (remoteAddress) => proxy["/interiors"].bypass({ socket: { remoteAddress } }) === undefined;

test("the interiors are only for this computer", () => {
    ["127.0.0.1", "::1", "::ffff:127.0.0.1"].forEach((address) => assert.ok(isPassed(address), address));
    ["192.168.1.7", "::ffff:10.0.0.2", "fe80::1", undefined].forEach((address) => assert.ok(!isPassed(address)));
});

test("the backend sees its own paths", () => {
    assert.equal(proxy["/interiors"].rewrite("/interiors/environments/A"), "/environments/A");
});
