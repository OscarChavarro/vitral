/** Emulation of `java.lang.Runtime`: the part about the processors. */
export class Runtime {
    /// OWN: the only one; lives until the program ends
    private static readonly currentRuntime = new Runtime();

    private constructor() {}

    /// BORROW (return): object of this class
    public static getRuntime(): Runtime {
        return Runtime.currentRuntime;
    }

    /** @return the processors that the platform gives to the program (`navigator.hardwareConcurrency`), or 1 */
    public availableProcessors(): number {
        const count = (globalThis as { navigator?: { hardwareConcurrency?: number } }).navigator?.hardwareConcurrency;
        return count !== undefined && count >= 1 ? Math.trunc(count) : 1;
    }
}
