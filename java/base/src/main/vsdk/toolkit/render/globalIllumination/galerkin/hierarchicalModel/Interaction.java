package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import vsdk.toolkit.common.logging.Logger;

/**
A link between two Galerkin elements: the handle of one row of the
GalerkinLinkTable of the solve, where its data lives (see that class). The
handles belong to the table: links are created with `create`,
`interactionDuplicate`, `uncountedDuplicate` or `createWork` and given
back with `interactionDestroy`, `release` or `releaseWork`, never copied.
*/
public class Interaction {
    private static int numberOfInteractions;
    private static int numberOfClusterToClusterInteractions;
    private static int numberOfClusterToSurfaceInteractions;
    private static int numberOfSurfaceToClusterInteractions;
    private static int numberOfSurfaceToSurfaceInteractions;

    /// BORROW: link table that owns this handle; outlives it.
    private GalerkinLinkTable tableRef;
    private int row;

    /** A handle without row; the table attaches its handles to their rows */
    Interaction() {
        tableRef = null;
        row = -1;
    }

    /// BORROW: `inTableRef`: kept in attribute `tableRef` (see its owner).
    void attach(GalerkinLinkTable inTableRef, int inRow) {
        tableRef = inTableRef;
        row = inRow;
    }

    /// BORROW (return): attribute `tableRef`.
    public GalerkinLinkTable getTable() {
        return tableRef;
    }

    public int getRow() {
        return row;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    public GalerkinElement getReceiverElement() {
        final int number = tableRef.getReceiver(row);
        return number < 0 ? null : tableRef.getElements().getElement(number);
    }

    /// BORROW: `elementRef`: valid during the call.
    public void setReceiverElement(GalerkinElement elementRef) {
        tableRef.setReceiver(row, elementRef == null ? -1 : elementRef.getNumber());
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    public GalerkinElement getSourceElement() {
        final int number = tableRef.getSource(row);
        return number < 0 ? null : tableRef.getElements().getElement(number);
    }

    /// BORROW: `elementRef`: valid during the call.
    public void setSourceElement(GalerkinElement elementRef) {
        tableRef.setSource(row, elementRef == null ? -1 : elementRef.getNumber());
    }

    /**
    Coupling coefficient of the index, stored top to bottom, left to right:
    the row has getCoefficientsPerLink coefficients of the table. Java: by
    index, where C++ getK returns the pointer to the coefficients of the row
    */
    public double getK(int index) {
        return tableRef.getCoefficient(row, index);
    }

    public void setK(int index, double value) {
        tableRef.setCoefficient(row, index, value);
    }

    /** Used for approximation error estimation over the link (always a single coefficient) */
    public double getDeltaK() {
        return tableRef.getDeltaK(row);
    }

    public void setDeltaK(double value) {
        tableRef.setDeltaK(row, value);
    }

    public byte getNumberOfBasisFunctionsOnReceiver() {
        return tableRef.getReceiverBasisSize(row);
    }

    public void setNumberOfBasisFunctionsOnReceiver(byte value) {
        tableRef.setReceiverBasisSize(row, value);
    }

    public byte getNumberOfBasisFunctionsOnSource() {
        return tableRef.getSourceBasisSize(row);
    }

    public void setNumberOfBasisFunctionsOnSource(byte value) {
        tableRef.setSourceBasisSize(row, value);
    }

    public byte getNumberOfReceiverCubaturePositions() {
        return tableRef.getReceiverCubatureSize(row);
    }

    public void setNumberOfReceiverCubaturePositions(byte value) {
        tableRef.setReceiverCubatureSize(row, value);
    }

    /** 255 ((byte)255 in Java) for full visibility, 0 for full occlusion */
    public byte getVisibility() {
        return tableRef.getVisibility(row);
    }

    public void setVisibility(byte value) {
        tableRef.setVisibility(row, value);
    }

    public static int getNumberOfInteractions() {
        return numberOfInteractions;
    }

    public static int getNumberOfClusterToClusterInteractions() {
        return numberOfClusterToClusterInteractions;
    }

    public static int getNumberOfClusterToSurfaceInteractions() {
        return numberOfClusterToSurfaceInteractions;
    }

    public static int getNumberOfSurfaceToClusterInteractions() {
        return numberOfSurfaceToClusterInteractions;
    }

    public static int getNumberOfSurfaceToSurfaceInteractions() {
        return numberOfSurfaceToSurfaceInteractions;
    }

    /** A new counted link in the link table of the state */
    /// BORROW: `galerkinStateRef`, `inReceiverElementRef`, `inSourceElementRef`, `inKRef`: valid
    /// during the call.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    public static Interaction create(
        GalerkinState galerkinStateRef,
        GalerkinElement inReceiverElementRef,
        GalerkinElement inSourceElementRef,
        double[] inKRef,
        double inDeltaK,
        byte inNumberOfBasisFunctionsOnReceiver,
        byte inNumberOfBasisFunctionsOnSource,
        byte inNumberOfReceiverCubaturePositions,
        byte inVisibility)
    {
        /// BORROW: result of `GalerkinState.getLinks`; valid in this method.
        GalerkinLinkTable linksRef = galerkinStateRef.getLinks();
        final int size = (inNumberOfBasisFunctionsOnReceiver & 0xFF) * (inNumberOfBasisFunctionsOnSource & 0xFF);
        if ( size > linksRef.getCoefficientsPerLink() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "create", "More coupling coefficients than the link table holds");
        }
        if ( (inNumberOfReceiverCubaturePositions & 0xFF) > 1 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
        }
        /// BORROW: result of `GalerkinLinkTable.allocate`; valid in this method.
        Interaction newInteractionRef = linksRef.allocate();
        newInteractionRef.setReceiverElement(inReceiverElementRef);
        newInteractionRef.setSourceElement(inSourceElementRef);
        newInteractionRef.setNumberOfBasisFunctionsOnReceiver(inNumberOfBasisFunctionsOnReceiver);
        newInteractionRef.setNumberOfBasisFunctionsOnSource(inNumberOfBasisFunctionsOnSource);
        newInteractionRef.setNumberOfReceiverCubaturePositions(inNumberOfReceiverCubaturePositions);
        newInteractionRef.setVisibility(inVisibility);
        for ( int i = 0; i < size; i++ ) {
            newInteractionRef.setK(i, inKRef[i]);
        }
        newInteractionRef.setDeltaK(inDeltaK);
        countCreated(newInteractionRef);
        return newInteractionRef;
    }

    /**
    A cleared row of the link table of the state, not counted, for a link
    under construction; give it back with releaseWork
    */
    /// BORROW: `galerkinStateRef`: valid during the call.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    public static Interaction createWork(GalerkinState galerkinStateRef) {
        return galerkinStateRef.getLinks().allocate();
    }

    /// BORROW: `interactionRef`: valid during the call.
    public static void releaseWork(Interaction interactionRef) {
        interactionRef.tableRef.release(interactionRef);
    }

    /** Gives back the row of a link without uncounting it (destruction of the hierarchy) */
    /// BORROW: `interactionRef`: valid during the call.
    public static void release(Interaction interactionRef) {
        interactionRef.tableRef.release(interactionRef);
    }

    /**
    Adds the interaction to the interaction counters
    */
    /// BORROW: `interactionRef`: valid during the call.
    public static void countCreated(Interaction interactionRef) {
        numberOfInteractions++;
        if ( interactionRef.getReceiverElement().isCluster() ) {
            if ( interactionRef.getSourceElement().isCluster() ) {
                numberOfClusterToClusterInteractions++;
            }
            else {
                numberOfSurfaceToClusterInteractions++;
            }
        }
        else {
            if ( interactionRef.getSourceElement().isCluster() ) {
                numberOfClusterToSurfaceInteractions++;
            }
            else {
                numberOfSurfaceToSurfaceInteractions++;
            }
        }
    }

    /**
    A new row of the table of the interaction with the same data
    */
    /// BORROW: `interactionRef`: valid during the call.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    private static Interaction allocateLike(Interaction interactionRef) {
        if ( (interactionRef.getNumberOfReceiverCubaturePositions() & 0xFF) > 1 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
        }
        /// BORROW: `tableRef`; valid in this method.
        GalerkinLinkTable linksRef = interactionRef.tableRef;
        /// BORROW: result of `GalerkinLinkTable.allocate`; valid in this method.
        Interaction newInteractionRef = linksRef.allocate();
        linksRef.setReceiver(newInteractionRef.row, linksRef.getReceiver(interactionRef.row));
        linksRef.setSource(newInteractionRef.row, linksRef.getSource(interactionRef.row));
        newInteractionRef.setNumberOfBasisFunctionsOnReceiver(interactionRef.getNumberOfBasisFunctionsOnReceiver());
        newInteractionRef.setNumberOfBasisFunctionsOnSource(interactionRef.getNumberOfBasisFunctionsOnSource());
        newInteractionRef.setNumberOfReceiverCubaturePositions(interactionRef.getNumberOfReceiverCubaturePositions());
        newInteractionRef.setVisibility(interactionRef.getVisibility());
        final int size = (interactionRef.getNumberOfBasisFunctionsOnReceiver() & 0xFF) * (interactionRef.getNumberOfBasisFunctionsOnSource() & 0xFF);
        for ( int i = 0; i < size; i++ ) {
            newInteractionRef.setK(i, interactionRef.getK(i));
        }
        newInteractionRef.setDeltaK(interactionRef.getDeltaK());
        return newInteractionRef;
    }

    /**
    Same as interactionDuplicate, but the copy is not counted: for threads that
    create interactions which a single thread counts later (countCreated)
    */
    /// BORROW: `interactionRef`: valid during the call.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    public static Interaction uncountedDuplicate(Interaction interactionRef) {
        return allocateLike(interactionRef);
    }

    /// BORROW: `interactionRef`: valid during the call.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    public static Interaction interactionDuplicate(Interaction interactionRef) {
        /// BORROW: result of `Interaction.allocateLike`; valid in this method.
        Interaction newInteractionRef = allocateLike(interactionRef);
        countCreated(newInteractionRef);
        return newInteractionRef;
    }

    /** Uncounts the link and gives back its row */
    /// BORROW: `interactionRef`: valid during the call.
    public static void interactionDestroy(Interaction interactionRef) {
        numberOfInteractions--;
        if ( interactionRef.getReceiverElement().isCluster() ) {
            if ( interactionRef.getSourceElement().isCluster() ) {
                numberOfClusterToClusterInteractions--;
            }
            else {
                numberOfSurfaceToClusterInteractions--;
            }
        }
        else {
            if ( interactionRef.getSourceElement().isCluster() ) {
                numberOfClusterToSurfaceInteractions--;
            }
            else {
                numberOfSurfaceToSurfaceInteractions--;
            }
        }
        interactionRef.tableRef.release(interactionRef);
    }
}
