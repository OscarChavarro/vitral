import { System } from "../../../../../../../java/lang/System.js";

type HostMemoryUsage = { (): { rss: number }; rss?: () => number };
type HostOperatingSystem = { totalmem?: () => number };
type HostProcess = {
    memoryUsage?: HostMemoryUsage;
    getBuiltinModule?: (name: string) => unknown;
};

/**
The resident memory budget of a solve (doc/discontinuityMeshing.md,
decision 15). On a machine without swap a process that keeps allocating
past the free memory does not fail: the kernel reclaims the page cache,
then thrashes, and the machine stops responding long before the out of
memory killer acts. The solver checks the resident size of the process
per patch and per block of its phases, and stops once it is over the
budget, with an error, while the machine still has room. The size is read
at most once per CHECK_INTERVAL_NANOSECONDS among all the workers (a read
per check cost more system time than the solve of a small scene). The first
check over the budget trips the guard; afterwards every check reports it,
without reading again. Shared by the workers.

TypeScript: the resident size is the host's process.memoryUsage.rss() (the
resident set of the whole Node process, its heaps included, as the C++
/proc/self/statm), and the physical memory os.totalmem(), reached through
process.getBuiltinModule("node:os"). A host without them (a browser) gives
0 for both, which disables the guard, as on VITRAL's minimal kernel. The
solver runs in one thread, so the counters are plain numbers, not atomics.
*/
export class MemoryGuard {
    private static readonly CHECK_INTERVAL_NANOSECONDS = 10000000;

    private readonly limitBytes: number;
    private trippedBytes: number; // 0, or the resident size that tripped the guard
    private nextCheck: number; // System.nanoTime of the next read

    /**
    @param inLimitBytes the budget; 0 or less: none
    */
    public constructor(inLimitBytes: number) {
        this.limitBytes = inLimitBytes;
        this.trippedBytes = 0;
        this.nextCheck = 0;
    }

    private static host(): HostProcess | undefined {
        return (globalThis as { process?: HostProcess }).process;
    }

    /** The resident size of the process, in bytes; 0 when unknown */
    public static residentBytes(): number {
        const usage = MemoryGuard.host()?.memoryUsage;
        if (usage === undefined) {
            return 0;
        }
        return typeof usage.rss === "function" ? usage.rss() : usage().rss;
    }

    /** The physical memory of the machine, in bytes; 0 when the system does not tell */
    public static physicalBytes(): number {
        const host = MemoryGuard.host();
        if (typeof host?.getBuiltinModule !== "function") {
            return 0;
        }
        const os = host.getBuiltinModule("node:os") as HostOperatingSystem | undefined;
        return typeof os?.totalmem === "function" ? os.totalmem() : 0;
    }

    /** True when the resident size is (or was once) over the budget; reads it at most once per interval */
    public check(): boolean {
        if (this.limitBytes <= 0) {
            return false;
        }
        if (this.trippedBytes !== 0) {
            return true;
        }
        const now = System.nanoTime();
        if (now < this.nextCheck) {
            return false;
        }
        this.nextCheck = now + MemoryGuard.CHECK_INTERVAL_NANOSECONDS;
        return this.checkNow();
    }

    /** As check, reading the resident size now */
    public checkNow(): boolean {
        if (this.limitBytes <= 0) {
            return false;
        }
        if (this.trippedBytes !== 0) {
            return true;
        }
        const resident = MemoryGuard.residentBytes();
        if (resident > this.limitBytes) {
            this.trippedBytes = resident;
            return true;
        }
        return false;
    }

    public isTripped(): boolean {
        return this.trippedBytes !== 0;
    }

    public getTrippedBytes(): number {
        return this.trippedBytes;
    }

    public getLimitBytes(): number {
        return this.limitBytes;
    }
}
