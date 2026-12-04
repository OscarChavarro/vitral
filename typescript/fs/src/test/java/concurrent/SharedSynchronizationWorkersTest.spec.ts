import { existsSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { Worker } from "node:worker_threads";
import { describe, expect, it } from "vitest";
import { SharedMemorySupport } from "@vitral/base/java/concurrent/SharedMemorySupport";

/*
The synchronization objects of `@vitral/base/java/concurrent` used by real
`node:worker_threads` that share one block of memory. The workers can not use
the aliases of this test runner, so they load the compiled `@vitral/base`
(`npm run build` first, as `npm run verify` does).
*/
const baseDist: URL = new URL("../../../../../base/dist/java/concurrent/", import.meta.url);

const WORKERS = 4;

const INCREMENTS = 2000;

const ITEMS = 1000;

const ROUNDS = 3;

// Words: lock, condition, next item, barrier count, barrier generation, failure, actions, ready
const WORDS = 8;

const workerSource = `
const { workerData, parentPort } = require("node:worker_threads");
(async () => {
    const dist = workerData.dist;
    const { SharedLock } = await import(dist + "SharedLock.js");
    const { SharedCondition } = await import(dist + "SharedCondition.js");
    const { SharedBarrier } = await import(dist + "SharedBarrier.js");
    const { SharedCounter } = await import(dist + "SharedCounter.js");
    const { words, sum, owners, worker, workers, increments, items, rounds } = workerData;
    const lock = new SharedLock(words, 0, 50);
    const condition = new SharedCondition(words, 1, lock, 50);
    const next = new SharedCounter(words, 2);
    const barrier = new SharedBarrier(words, 3, 4, workers, 50, 5);
    const ready = new SharedCounter(words, 7);

    // A condition: every worker waits until all of them are ready
    lock.lock();
    if (ready.incrementAndGet() === workers) {
        condition.signalAll();
    }
    while (ready.get() < workers) {
        condition.await();
    }
    lock.unlock();

    for (let round = 0; round < rounds; round++) {
        // Mutual exclusion over a non atomic read-modify-write
        for (let i = 0; i < increments; i++) {
            lock.lock();
            sum[0] = sum[0] + 1;
            lock.unlock();
        }
        // Work handed out by a counter: every item taken exactly once
        let item;
        while ((item = next.getAndAdd(1)) < items) {
            Atomics.add(owners, round * items + item, 1);
        }
        // The last one to arrive resets the counter for the next round
        if (!barrier.arrive(() => { next.set(0); Atomics.add(words, 6, 1); })) {
            throw new Error("barrier failed");
        }
    }
    parentPort.postMessage("done");
})().catch((error) => { throw error; });
`;

function runWorker(data: Record<string, unknown>): Promise<void> {
    return new Promise<void>((resolve, reject) => {
        const worker: Worker = new Worker(workerSource, { eval: true, workerData: data });
        worker.once("message", () => resolve());
        worker.once("error", reject);
        worker.once("exit", (code: number) => {
            if (code !== 0) reject(new Error("worker exited with " + code));
        });
    });
}

describe("SharedSynchronizationWorkersTest", () => {
    it("given workers sharing memory when synchronizing then lock, condition, counter and barrier hold", async () => {
        // 1. Arrange
        const words: Int32Array = SharedMemorySupport.newWords(WORDS);

        const runs: Promise<void>[] = [];

        // Action
        const sum: Float64Array = new Float64Array(SharedMemorySupport.newBuffer(8));
        const owners: Int32Array = new Int32Array(SharedMemorySupport.newBuffer(4 * ITEMS * ROUNDS));

        // Assert
        expect(existsSync(fileURLToPath(new URL("SharedBarrier.js", baseDist))), "build @vitral/base first").toBe(true);

        // Action
        for (let w = 0; w < WORKERS; w++) {
            runs.push(
                runWorker({
                    dist: baseDist.href,
                    words,
                    sum,
                    owners,
                    worker: w,
                    workers: WORKERS,
                    increments: INCREMENTS,
                    items: ITEMS,
                    rounds: ROUNDS,
                }),
            );
        }
        await Promise.all(runs);

        // Assert
        expect(sum[0]).toBe(WORKERS * INCREMENTS * ROUNDS);

        // Action
        const firstStored = Atomics.load(words, 6);
        const secondStored = Atomics.load(words, 4);
        const thirdStored = Atomics.load(words, 0);

        // Assert
        for (let i = 0; i < owners.length; i++) {
            if (owners[i] !== 1) {
                throw new Error("item " + i + " taken " + owners[i] + " times");
            }
        }
        expect(firstStored).toBe(ROUNDS); // one barrier action per round
        expect(secondStored).toBe(ROUNDS); // generations
        expect(thirdStored).toBe(0); // lock free
    }, 60000);
});
