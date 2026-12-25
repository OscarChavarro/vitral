import type { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import type { GalerkinElementTable } from "../hierarchicalModel/GalerkinElementTable.js";
import type { GalerkinLinkListTable } from "../hierarchicalModel/GalerkinLinkListTable.js";
import type { GalerkinLinkTable } from "../hierarchicalModel/GalerkinLinkTable.js";
import { HierarchicalRefinementStrategy } from "./HierarchicalRefinementStrategy.js";
import {
    RefinementWorkerInput,
    type GalerkinVisibilityRestorer,
    type RefinementWorkerInputData,
    type RefinementWorkerSetup,
} from "./RefinementWorkerInput.js";
import { RefinementWorkers, type RefinementWorkerRequest } from "./RefinementWorkers.js";

/**
The whole run of a parallel Jacobi worker thread (see RefinementWorkers),
called by the worker module of the application: it joins the threads of the
main one and serves the refinement phase of every iteration, over the
Galerkin state it makes from the input of the first table layout
(RefinementWorkerInput) and the visibility query the host's restorer makes,
until the program ends. It runs nothing else of the program (step 10 of
`doc/typeScriptSharedMemoryAllocationPlan.md`). TypeScript adaptation, without
C++ counterpart.
*/
export class RefinementWorkerRuntime {
    private constructor() {}

    /** Never returns: the worker ends with the program */
    /// BORROW: `requestRef`: valid during the call
    public static run(requestRef: RefinementWorkerRequest, visibilityRestorer: GalerkinVisibilityRestorer): never {
        RefinementWorkers.join(requestRef);
        /// BORROW: result of `RefinementWorkers.getCurrent`; valid in this function
        const workersRef = RefinementWorkers.getCurrent()!;
        const numberOfThreads = workersRef.getNumberOfWorkers();
        return workersRef.serve(
            (
                input: RefinementWorkerInputData,
                elements: GalerkinElementTable,
                links: GalerkinLinkTable,
                lists: GalerkinLinkListTable,
            ): RefinementWorkerSetup =>
                RefinementWorkerInput.restore(input, elements, links, lists, visibilityRestorer),
            (setup: RefinementWorkerSetup, _parentElement: GalerkinElement): void => {
                HierarchicalRefinementStrategy.refinementPhase(
                    setup.galerkinState,
                    workersRef,
                    numberOfThreads,
                    setup.epsilon,
                );
            },
        );
    }
}
