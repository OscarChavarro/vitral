import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import type { GalerkinElement } from "./GalerkinElement.js";
import type { GalerkinLinkTable } from "./GalerkinLinkTable.js";
import type { GalerkinState } from "./GalerkinState.js";

/**
A link between two Galerkin elements: the handle of one row of the
GalerkinLinkTable of the solve, where its data lives (see that class). The
handles belong to the table: links are created with `create`,
`interactionDuplicate`, `uncountedDuplicate` or `createWork` and given
back with `interactionDestroy`, `release` or `releaseWork`, never constructed
by the solver code.
*/
export class Interaction {
    private static numberOfInteractions = 0;
    private static numberOfClusterToClusterInteractions = 0;
    private static numberOfClusterToSurfaceInteractions = 0;
    private static numberOfSurfaceToClusterInteractions = 0;
    private static numberOfSurfaceToSurfaceInteractions = 0;

    /// BORROW: link table that owns this handle; outlives it
    private tableRef: GalerkinLinkTable | null = null;
    private row = -1;
    // TypeScript: the view of the coefficients of the row, made once (the C++
    // getK returns a pointer into the column, which costs nothing)
    /// BORROW: view of the coefficients of the row of this link in its table; valid while the link is attached
    private coefficientsRef: Float64Array | null = null;

    /** A handle without row; the table attaches its handles to their rows */
    public constructor() {}

    /// BORROW: `inTableRef`: kept in attribute `tableRef`
    public attach(inTableRef: GalerkinLinkTable, inRow: number): void {
        this.tableRef = inTableRef;
        this.row = inRow;
        this.coefficientsRef = null;
    }

    /// BORROW (return): attribute `tableRef`
    public getTable(): GalerkinLinkTable {
        return this.tableRef!;
    }

    public getRow(): number {
        return this.row;
    }

    /** The receiver element, null for a cleared row (typed as the former field) */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getReceiverElement(): GalerkinElement {
        const number = this.tableRef!.getReceiver(this.row);
        return (number < 0 ? null : this.tableRef!.getElements().getElement(number)) as GalerkinElement;
    }

    /// BORROW: `elementRef`: valid during the call
    public setReceiverElement(elementRef: GalerkinElement | null): void {
        this.tableRef!.setReceiver(this.row, elementRef === null ? -1 : elementRef.getNumber());
    }

    /** The source element, null for a cleared row (typed as the former field) */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getSourceElement(): GalerkinElement {
        const number = this.tableRef!.getSource(this.row);
        return (number < 0 ? null : this.tableRef!.getElements().getElement(number)) as GalerkinElement;
    }

    /// BORROW: `elementRef`: valid during the call
    public setSourceElement(elementRef: GalerkinElement | null): void {
        this.tableRef!.setSource(this.row, elementRef === null ? -1 : elementRef.getNumber());
    }

    /**
    Coupling coefficients, stored top to bottom, left to right: the
    coefficients of the row (getCoefficientsPerLink of the table)
    */
    /// BORROW (return): attribute `coefficientsRef`
    public getK(): Float64Array {
        if (this.coefficientsRef === null) {
            this.coefficientsRef = this.tableRef!.getCoefficients(this.row);
        }
        return this.coefficientsRef;
    }

    /** Used for approximation error estimation over the link (always a single coefficient) */
    public getDeltaK(): number {
        return this.tableRef!.getDeltaK(this.row);
    }

    public setDeltaK(value: number): void {
        this.tableRef!.setDeltaK(this.row, value);
    }

    public getNumberOfBasisFunctionsOnReceiver(): number {
        return this.tableRef!.getReceiverBasisSize(this.row);
    }

    public setNumberOfBasisFunctionsOnReceiver(value: number): void {
        this.tableRef!.setReceiverBasisSize(this.row, value);
    }

    public getNumberOfBasisFunctionsOnSource(): number {
        return this.tableRef!.getSourceBasisSize(this.row);
    }

    public setNumberOfBasisFunctionsOnSource(value: number): void {
        this.tableRef!.setSourceBasisSize(this.row, value);
    }

    public getNumberOfReceiverCubaturePositions(): number {
        return this.tableRef!.getReceiverCubatureSize(this.row);
    }

    public setNumberOfReceiverCubaturePositions(value: number): void {
        this.tableRef!.setReceiverCubatureSize(this.row, value);
    }

    /** 255 for full visibility, 0 for full occlusion */
    public getVisibility(): number {
        return this.tableRef!.getVisibility(this.row);
    }

    public setVisibility(value: number): void {
        this.tableRef!.setVisibility(this.row, value);
    }

    public static getNumberOfInteractions(): number {
        return Interaction.numberOfInteractions;
    }

    public static getNumberOfClusterToClusterInteractions(): number {
        return Interaction.numberOfClusterToClusterInteractions;
    }

    public static getNumberOfClusterToSurfaceInteractions(): number {
        return Interaction.numberOfClusterToSurfaceInteractions;
    }

    public static getNumberOfSurfaceToClusterInteractions(): number {
        return Interaction.numberOfSurfaceToClusterInteractions;
    }

    public static getNumberOfSurfaceToSurfaceInteractions(): number {
        return Interaction.numberOfSurfaceToSurfaceInteractions;
    }

    /** A new counted link in the link table of the state */
    /// BORROW: `galerkinStateRef`, `inReceiverElementRef`, `inSourceElementRef`, `inKRef`: valid during the call
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public static create(
        galerkinStateRef: GalerkinState,
        inReceiverElementRef: GalerkinElement,
        inSourceElementRef: GalerkinElement,
        inKRef: ArrayLike<number>,
        inDeltaK: number,
        inNumberOfBasisFunctionsOnReceiver: number,
        inNumberOfBasisFunctionsOnSource: number,
        inNumberOfReceiverCubaturePositions: number,
        inVisibility: number,
    ): Interaction {
        /// BORROW: result of `GalerkinState.getLinks`; valid in this function
        const linksRef = galerkinStateRef.getLinks();
        const size = inNumberOfBasisFunctionsOnReceiver * inNumberOfBasisFunctionsOnSource;
        if (size > linksRef.getCoefficientsPerLink()) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "Interaction::create",
                "More coupling coefficients than the link table holds",
            );
        }
        if (inNumberOfReceiverCubaturePositions > 1) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "interactionCreate",
                "Not yet implemented for higher order approximations",
            );
        }
        /// BORROW: result of `GalerkinLinkTable.allocate`; valid in this function
        const newInteractionRef = linksRef.allocate();
        newInteractionRef.setReceiverElement(inReceiverElementRef);
        newInteractionRef.setSourceElement(inSourceElementRef);
        newInteractionRef.setNumberOfBasisFunctionsOnReceiver(inNumberOfBasisFunctionsOnReceiver);
        newInteractionRef.setNumberOfBasisFunctionsOnSource(inNumberOfBasisFunctionsOnSource);
        newInteractionRef.setNumberOfReceiverCubaturePositions(inNumberOfReceiverCubaturePositions);
        newInteractionRef.setVisibility(inVisibility);
        const K = newInteractionRef.getK();
        for (let i = 0; i < size; i++) {
            K[i] = inKRef[i]!;
        }
        newInteractionRef.setDeltaK(inDeltaK);
        Interaction.countCreated(newInteractionRef);
        return newInteractionRef;
    }

    /**
    A cleared row of the link table of the state, not counted, for a link
    under construction; give it back with releaseWork
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public static createWork(galerkinStateRef: GalerkinState): Interaction {
        return galerkinStateRef.getLinks().allocate();
    }

    /// BORROW: `interactionRef`: valid during the call
    public static releaseWork(interactionRef: Interaction): void {
        interactionRef.tableRef!.release(interactionRef);
    }

    /** Gives back the row of a link without uncounting it (destruction of the hierarchy) */
    /// BORROW: `interactionRef`: valid during the call
    public static release(interactionRef: Interaction): void {
        interactionRef.tableRef!.release(interactionRef);
    }

    /** Adds the interaction to the interaction counters */
    /// BORROW: `interactionRef`: valid during the call
    public static countCreated(interactionRef: Interaction): void {
        Interaction.numberOfInteractions++;
        if (interactionRef.getReceiverElement().isCluster()) {
            if (interactionRef.getSourceElement().isCluster()) {
                Interaction.numberOfClusterToClusterInteractions++;
            } else {
                Interaction.numberOfSurfaceToClusterInteractions++;
            }
        } else {
            if (interactionRef.getSourceElement().isCluster()) {
                Interaction.numberOfClusterToSurfaceInteractions++;
            } else {
                Interaction.numberOfSurfaceToSurfaceInteractions++;
            }
        }
    }

    /**
    A new row of the table of the interaction with the same data
    */
    /// BORROW: `interactionRef`: valid during the call
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    private static allocateLike(interactionRef: Interaction): Interaction {
        if (interactionRef.getNumberOfReceiverCubaturePositions() > 1) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "interactionCreate",
                "Not yet implemented for higher order approximations",
            );
        }
        /// BORROW: attribute `tableRef`; valid in this function
        const linksRef = interactionRef.tableRef!;
        /// BORROW: result of `GalerkinLinkTable.allocate`; valid in this function
        const newInteractionRef = linksRef.allocate();
        linksRef.setReceiver(newInteractionRef.row, linksRef.getReceiver(interactionRef.row));
        linksRef.setSource(newInteractionRef.row, linksRef.getSource(interactionRef.row));
        newInteractionRef.setNumberOfBasisFunctionsOnReceiver(interactionRef.getNumberOfBasisFunctionsOnReceiver());
        newInteractionRef.setNumberOfBasisFunctionsOnSource(interactionRef.getNumberOfBasisFunctionsOnSource());
        newInteractionRef.setNumberOfReceiverCubaturePositions(interactionRef.getNumberOfReceiverCubaturePositions());
        newInteractionRef.setVisibility(interactionRef.getVisibility());
        const size =
            interactionRef.getNumberOfBasisFunctionsOnReceiver() * interactionRef.getNumberOfBasisFunctionsOnSource();
        const K = interactionRef.getK();
        /// BORROW: result of `Interaction.getK`; valid in this function
        const newKRef = newInteractionRef.getK();
        for (let i = 0; i < size; i++) {
            newKRef[i] = K[i]!;
        }
        newInteractionRef.setDeltaK(interactionRef.getDeltaK());
        return newInteractionRef;
    }

    /**
    Same as interactionDuplicate, but the copy is not counted: for threads that
    create interactions which a single thread counts later (countCreated)
    */
    /// BORROW: `interactionRef`: valid during the call
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public static uncountedDuplicate(interactionRef: Interaction): Interaction {
        return Interaction.allocateLike(interactionRef);
    }

    /// BORROW: `interactionRef`: valid during the call
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public static interactionDuplicate(interactionRef: Interaction): Interaction {
        /// BORROW: result of `Interaction.allocateLike`; valid in this function
        const newInteractionRef = Interaction.allocateLike(interactionRef);
        Interaction.countCreated(newInteractionRef);
        return newInteractionRef;
    }

    /** Uncounts the link and gives back its row */
    /// BORROW: `interactionRef`: valid during the call
    public static interactionDestroy(interactionRef: Interaction): void {
        Interaction.numberOfInteractions--;
        if (interactionRef.getReceiverElement().isCluster()) {
            if (interactionRef.getSourceElement().isCluster()) {
                Interaction.numberOfClusterToClusterInteractions--;
            } else {
                Interaction.numberOfSurfaceToClusterInteractions--;
            }
        } else {
            if (interactionRef.getSourceElement().isCluster()) {
                Interaction.numberOfClusterToSurfaceInteractions--;
            } else {
                Interaction.numberOfSurfaceToSurfaceInteractions--;
            }
        }
        interactionRef.tableRef!.release(interactionRef);
    }
}
