import { beforeEach, describe, expect, it, vi } from "vitest";
import { JavaError, OutOfMemoryError } from "@vitral/base";
import { NodeWorkerExecutor } from "../../../main/java/concurrent/NodeWorkerExecutor.js";

const failure = vi.hoisted(() => ({ code: "" }));

// A system that makes no thread: `Worker` throws the error of Node
vi.mock("node:worker_threads", () => ({
    Worker: class {
        public constructor() {
            throw Object.assign(new Error("Worker initialization failure: EAGAIN"), { code: failure.code });
        }
    },
}));

describe("NodeWorkerExecutorTest", () => {
    beforeEach(() => {
        failure.code = "ERR_WORKER_INIT_FAILED";
    });

    it("FailsWhenTheSystemHasNoRoomForTheThread", () => {
        expect(() => new NodeWorkerExecutor("/worker.js")).toThrow(OutOfMemoryError);
        expect(() => new NodeWorkerExecutor("/worker.js")).toThrow(JavaError);
    });

    it("KeepsTheOtherErrors", () => {
        failure.code = "ERR_WORKER_PATH";

        expect(() => new NodeWorkerExecutor("/worker.js")).not.toThrow(OutOfMemoryError);
        expect(() => new NodeWorkerExecutor("/worker.js")).toThrow("EAGAIN");
    });
});
