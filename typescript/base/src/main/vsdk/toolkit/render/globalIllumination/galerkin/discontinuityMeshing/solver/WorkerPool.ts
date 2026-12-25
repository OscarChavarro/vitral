/**
The workers of the parallel phases (doc/discontinuityMeshing.md, decision
15). In C++ the pool keeps its threads from its construction to its
destruction, worker 0 being the calling thread, and run hands a task to
every worker and returns when all of them have finished it.

TypeScript: no threads. A Node worker has a heap of its own, so the
workers of the solver would need its element trees, links and patch meshes
in shared memory, as the Galerkin refinement workers have
(RefinementWorkers); that, and the memory use of the TypeScript port, is
not done yet. run calls the task of every worker in turn, in the calling
thread, worker 0 first. The phases hand out their items through counters
that the first worker empties, and every item writes only its own results,
so the solve is the one of the C++ at any number of threads.
*/
export class WorkerPool {
    private readonly numberOfWorkers: number;

    /**
    @param inNumberOfWorkers the workers whose tasks run
    */
    public constructor(inNumberOfWorkers: number) {
        this.numberOfWorkers = inNumberOfWorkers < 1 ? 1 : Math.trunc(inNumberOfWorkers);
    }

    public getNumberOfWorkers(): number {
        return this.numberOfWorkers;
    }

    /** Runs the task on every worker and waits for all of them */
    /// BORROW: `taskRef`: valid during the call
    public run(taskRef: WorkerPool.Task): void {
        for (let worker = 0; worker < this.numberOfWorkers; worker++) {
            taskRef.work(worker);
        }
    }
}

export namespace WorkerPool {
    /** The work of one phase: called once per worker */
    export interface Task {
        work(worker: number): void;
    }
}
