import type { DeterminantStrategy } from "./DeterminantStrategy.js";
import type { InverseStrategy } from "./InverseStrategy.js";
export interface LinearAlgebraBackend {
    id(): string;
    /// BORROW (return): object of this one; valid while it lives
    determinantStrategy(): DeterminantStrategy;
    /// BORROW (return): object of this one; valid while it lives
    inverseStrategy(): InverseStrategy;
}
