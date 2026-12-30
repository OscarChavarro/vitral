import type { MatrixNxM } from "../../mathCore/linealAlgebra/MatrixNxM.js";
import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import type { DeterminantStrategy } from "./DeterminantStrategy.js";
import type { InverseStrategy } from "./InverseStrategy.js";
import type { LinearAlgebraBackend } from "./LinearAlgebraBackend.js";
import { ComputeStrategy, StrategySelector } from "./StrategySelector.js";

/**
Java's `strategy instanceof DeterminantStrategy`: TypeScript interfaces have
no runtime type, so the check looks for the interface's methods.
*/
const isDeterminantStrategy = (strategy: unknown): strategy is DeterminantStrategy =>
    typeof strategy === "object" &&
    strategy !== null &&
    typeof (strategy as DeterminantStrategy).id === "function" &&
    typeof (strategy as DeterminantStrategy).determinant === "function";

/** Java's `strategy instanceof InverseStrategy`, as `isDeterminantStrategy`. */
const isInverseStrategy = (strategy: unknown): strategy is InverseStrategy =>
    typeof strategy === "object" &&
    strategy !== null &&
    typeof (strategy as InverseStrategy).id === "function" &&
    typeof (strategy as InverseStrategy).inverse === "function";

/**
Java's package-private nested class `LinearAlgebraEngine.DefaultBackend`.
*/
export class DefaultBackend implements LinearAlgebraBackend {
    /// BORROW: strategy of the caller; must live until it is replaced
    private readonly determinantRef: DeterminantStrategy;
    /// BORROW: strategy of the caller; must live until it is replaced
    private readonly inverseRef: InverseStrategy;

    public constructor(strategy: unknown) {
        if (!isDeterminantStrategy(strategy)) {
            throw new IllegalArgumentException("strategy must implement DeterminantStrategy");
        }
        if (!isInverseStrategy(strategy)) {
            throw new IllegalArgumentException("strategy must implement InverseStrategy");
        }
        this.determinantRef = strategy;
        this.inverseRef = strategy;
    }

    public id(): string {
        return this.determinantRef.id();
    }

    /// BORROW (return): attribute `determinantRef`
    public determinantStrategy(): DeterminantStrategy {
        return this.determinantRef;
    }

    /// BORROW (return): attribute `inverseRef`
    public inverseStrategy(): InverseStrategy {
        return this.inverseRef;
    }
}

export class LinearAlgebraEngine {
    /**
    Java's `static final DEFAULT_ENGINE`. `StrategySelector` and this module
    import each other, so the instance is created on the first call instead
    of at module load; every call still returns the same instance.
    */
    private static DEFAULT_ENGINE: LinearAlgebraEngine | null = null;

    /// BORROW: backend of the caller; must live until it is replaced
    private readonly backendInstanceRef: LinearAlgebraBackend;

    public constructor(backend: LinearAlgebraBackend | null) {
        if (backend === null || backend === undefined) {
            throw new IllegalArgumentException("backend cannot be null");
        }
        this.backendInstanceRef = backend;
    }

    public static defaultEngine(): LinearAlgebraEngine {
        if (LinearAlgebraEngine.DEFAULT_ENGINE === null) {
            LinearAlgebraEngine.DEFAULT_ENGINE = LinearAlgebraEngine.fromStrategy(ComputeStrategy.NAIVE_COFACTOR_CPU);
        }
        return LinearAlgebraEngine.DEFAULT_ENGINE;
    }

    public static fromStrategy(strategy: ComputeStrategy | null): LinearAlgebraEngine {
        /// OWN: released at the end of this function
        const selector: StrategySelector = new StrategySelector();
        return new LinearAlgebraEngine(selector.select(strategy));
    }

    public determinant(matrix: MatrixNxM | null): number {
        return this.backendInstanceRef.determinantStrategy().determinant(matrix as MatrixNxM);
    }

    public inverse(matrix: MatrixNxM | null): MatrixNxM {
        return this.backendInstanceRef.inverseStrategy().inverse(matrix as MatrixNxM);
    }

    /// BORROW (return): attribute `backendInstanceRef`
    public backend(): LinearAlgebraBackend {
        return this.backendInstanceRef;
    }
}
