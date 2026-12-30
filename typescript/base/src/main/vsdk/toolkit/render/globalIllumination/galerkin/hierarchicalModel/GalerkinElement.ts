import { ColorRgbCell } from "../../../../common/color/ColorRgbCell.js";
import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { Matrix2x2 } from "../../../../mathCore/linealAlgebra/Matrix2x2.js";
import { Vector2Dd } from "../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import type { PlanarFace } from "../../../../environment/geometry/element/PlanarFace.js";
import { CubatureDegree } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureDegree.js";
import { CubatureFamily } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureFamily.js";
import { QuadrilateralCubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.js";
import { TriangleCubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.js";
import { Double } from "../../../../../../java/lang/Double.js";
import { GalerkinBasisType } from "../configuration/GalerkinBasisType.js";
import { GalerkinElementRenderMode } from "../configuration/GalerkinElementRenderMode.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import type { ShaftPolygon } from "../shaftCulling/ShaftPolygon.js";
import { GalerkinBasis } from "./GalerkinBasis.js";
import { GalerkinElementFlags } from "./GalerkinElementFlags.js";
import type { GalerkinElementTable } from "./GalerkinElementTable.js";
import type { GalerkinLinkListTable } from "./GalerkinLinkListTable.js";
import type { GalerkinState } from "./GalerkinState.js";
import { Interaction } from "./Interaction.js";

type Matrix2x2Quad = [Matrix2x2, Matrix2x2, Matrix2x2, Matrix2x2];
type QuadPoints = [Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd];
type OctPoints = [Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd];

/**
The Galerkin radiosity specific data to be kept with every surface or
cluster element. A flag indicates whether a given element is a cluster or
surface elements. There are only a few differences between surface and cluster
elements: cluster elements always have a constant basis on them, they hold
the index of the node of the GalerkinGeometryTable to which they are
associated, while a surface element holds the index of the face of the
GalerkinFaceTable to which it belongs, they have only irregular sub-elements,
and no up trans

The element is the handle of one row of the GalerkinElementTable of its
state (the flat columns of the Galerkin data). The handle keeps the data that
cannot be a flat column yet: the face or node index, the state, the id, the
up-transform, the parent and child references and the irregular sub-element
list. The list of its links lives in the GalerkinLinkListTable of the state.
*/
export class GalerkinElement {
    private static numberOfElements = 0;
    private static numberOfClusters = 0;

    // What stays in the handle: references and variable-length data, which
    // cannot be columns of a flat (shareable) table yet
    private faceIndex: number; // The face of a surface element in the face table of the state, -1 for a cluster
    private node: number; // The node of a cluster element in the geometry table of the state, -1 for a surface element
    /// BORROW: state of the solver; outlives its elements
    private readonly galerkinStateRef: GalerkinState;
    /// BORROW: element table of the state; outlives its elements
    private readonly tableRef: GalerkinElementTable; // The element table of galerkinState, where the row lives
    private readonly number: number; // The row of the element in the table
    // The link list table of galerkinState, where the list of the links of the
    // element lives: when using a shooting algorithm, the links are kept with
    // the source element. When doing gathering, the links are kept with the
    // receiver element. TypeScript: null for an uncommitted element (a
    // parallel Jacobi worker's scratch sub-element, which has no links)
    /// BORROW: link list table of the state; outlives its elements
    private readonly linkListsRef: GalerkinLinkListTable | null;
    private id: number; // Unique id of the element, from 1
    /// ARENA: parent in the element or cluster tree of the solver, or null
    private parentRef: GalerkinElement | null; // Parent element in the hierarchy, or null
    // The four regular sub-elements of a surface element (triangles and
    // quadrilaterals are subdivided in four), or null when not subdivided
    /// OWN: array and its 4 elements; released with this object
    private regularSubElements: Array<GalerkinElement | null> | null;
    /// OWN: the list only, released with this object; its clusters are held until
    /// `ClusterCreationStrategy.destroyClusterHierarchy`, and its surface elements belong to the state
    private irregularSubElements: GalerkinElement[] | null; // Sub-elements of a cluster, or null
    // Relates the (u, v) parameters of a regular sub-element to those of its
    // parent, null for a top-level element
    private transformToParent: Matrix2x2 | null;
    // Views of the colour cells of the row in the table, made once. As the C++
    // coefficient pointers, they cover all the coefficients of the row
    // (coefficientsPerElement), of which the first basis size are in use
    /// OWN: views over the table of the elements; released with this element
    private radianceViews: ColorRgbCell[];
    /// OWN: views over the table of the elements; released with this element
    private receivedRadianceViews: ColorRgbCell[];
    /// OWN: views over the table of the elements, null until asked for; released with this element
    private unShotRadianceViews: ColorRgbCell[] | null; // Made when the row first gets un-shot radiance
    /// OWN: part of this object; released with it
    private edView: ColorRgbCell;
    /// OWN: part of this object; released with it
    private rdView: ColorRgbCell;

    /** Inner constructor: a sub-element of the solve (as C++) */
    public static readonly COMMITTED = 0;
    /**
    Inner constructor, TypeScript parallel Jacobi: a sub-element made by a
    thread during the refinement phase in its scratch table (not counted, id 0,
    no link list); the commit makes the committed one, in the serial order
    */
    public static readonly UNCOMMITTED = 1;
    /**
    Inner constructor, TypeScript parallel Jacobi worker: the handle of a row of
    the owner's table, attached read-only (nothing is written): its parent,
    face and transform come from the columns and the parent's handle
    */
    public static readonly ATTACHED = 2;
    /**
    Inner constructor, TypeScript parallel Jacobi worker: the handle of a row of
    the owner's table for a top-level or cluster element, attached read-only;
    the worker then binds it to its face or node (attachTopLevel,
    attachCluster) and its parent (attachParentFromColumn)
    */
    public static readonly ATTACHED_TOP_OR_CLUSTER = 3;

    private static readonly quadToParentTransformMatrix = GalerkinElement.buildQuadTransforms();
    private static readonly triangleToParentTransformMatrix = GalerkinElement.buildTriangleTransforms();

    private static buildQuadTransforms(): Matrix2x2Quad {
        return [
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.5),
        ];
    }

    private static buildTriangleTransforms(): Matrix2x2Quad {
        return [
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
            new Matrix2x2(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5),
        ];
    }

    /**
    The handle of a row reserved by the caller in the element table of the
    state (C++'s private constructor; createTopLevel and createCluster reserve
    the row of a top-level or cluster element). TypeScript: the table and the
    mode are those of the parallel Jacobi forms (COMMITTED by default)
    */
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef`
    /// BORROW: `inTableRef`: kept in attribute `tableRef`; must outlive this object
    public constructor(
        inGalerkinStateRef: GalerkinState,
        inNumber: number,
        inTableRef: GalerkinElementTable | null = null,
        inMode: number = GalerkinElement.COMMITTED,
    ) {
        this.faceIndex = -1;
        this.node = -1;
        this.galerkinStateRef = inGalerkinStateRef;
        this.tableRef = inTableRef ?? inGalerkinStateRef.getElements();
        this.number = inNumber;
        this.linkListsRef = inMode === GalerkinElement.UNCOMMITTED ? null : inGalerkinStateRef.getLinkLists();
        this.id = 0;
        this.parentRef = null;
        this.regularSubElements = null;
        this.irregularSubElements = null;
        this.transformToParent = null;
        if (inMode === GalerkinElement.COMMITTED) {
            this.linkListsRef!.prepare(this.number);
        }
        this.tableRef.attach(this.number, this);
        this.radianceViews = [];
        this.receivedRadianceViews = [];
        this.unShotRadianceViews = null;
        this.edView = this.rdView = null as unknown as ColorRgbCell;
        this.makeViews();

        if (inMode === GalerkinElement.ATTACHED) {
            this.attachFromColumns();
            return;
        }
        if (inMode === GalerkinElement.ATTACHED_TOP_OR_CLUSTER) {
            return;
        }

        // As the C++ inner constructor
        this.setId(inMode === GalerkinElement.UNCOMMITTED ? 0 : GalerkinElement.numberOfElements + 1); // Let the IDs start from 1, not 0
        this.setPotential(0.0);
        this.setReceivedPotential(0.0);
        this.setUnShotPotential(0.0);
        this.setDirectPotential(0.0);
        this.setParent(null);
        this.setRegularSubElements(null);
        this.setIrregularSubElements(null);
        this.setTransformToParent(null);
        this.setArea(0.0);
        this.setChildNumber(GalerkinElementRenderMode.NOT_A_REGULAR_SUB_ELEMENT);
        this.setBasisSize(0);
        this.setBasisUsed(0);
        this.setNumberOfPatches(1); // Correct for surface elements, it will be computed later for clusters
        this.setMinimumArea(Double.MAX_VALUE);
        this.setBlockerSize(0.0); // Correct eq. blocker size will be computed later on
        if (inMode === GalerkinElement.COMMITTED) {
            GalerkinElement.numberOfElements++;
        }
    }

    /** Creates the top-level (surface) element of a face of the face table of the state */
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef`
    /// OWN (return): new object; the caller owns it
    public static createTopLevel(inGalerkinStateRef: GalerkinState, inFaceIndex: number): GalerkinElement {
        /// OWN: returned to the caller
        const element = new GalerkinElement(inGalerkinStateRef, inGalerkinStateRef.prepareElements().reserve(1));
        element.initTopLevel(inFaceIndex);
        return element;
    }

    private initTopLevel(inFaceIndex: number): void {
        this.faceIndex = inFaceIndex;
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = this.galerkinStateRef.getFaces()!;
        this.setArea(facesRef.getFace(this.faceIndex).getArea());
        this.setMinimumArea(this.getArea());
        this.setBlockerSize(2.0 * Math.sqrt(this.getArea() / Math.PI));
        this.setDirectPotential(0.0); // Every face starts without direct potential (GalerkinDirectPotentials)

        this.setRd(new ColorRgbMutable(facesRef.getRd(this.faceIndex)));
        if (facesRef.isLightSource(this.faceIndex)) {
            this.setFlags(this.getFlags() | GalerkinElementFlags.IS_LIGHT_SOURCE_MASK);
            this.setEd(new ColorRgbMutable(facesRef.getEd(this.faceIndex)));
            this.getEd().scaleInverse(Math.PI, this.getEd()); // C++: setEd(getEd().scaleInverse(M_PI))
        }

        this.reAllocCoefficients();
    }

    /**
    Creates the cluster element of a node of the geometry table of the state;
    its area still needs to be determined
    */
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef`
    /// OWN (return): new object; the caller owns it
    public static createCluster(inGalerkinStateRef: GalerkinState, inNode: number): GalerkinElement {
        /// OWN: returned to the caller
        const element = new GalerkinElement(inGalerkinStateRef, inGalerkinStateRef.prepareElements().reserve(1));
        element.initCluster(inNode);
        return element;
    }

    private initCluster(inNode: number): void {
        this.node = inNode;
        this.setArea(0.0); // Needs to be computed after the whole cluster hierarchy has been constructed
        this.setFlags(this.getFlags() | GalerkinElementFlags.IS_CLUSTER_MASK);
        this.reAllocCoefficients();
        this.getRd().set(1.0, 1.0, 1.0); // C++: setRd(ColorRgb(1.0, 1.0, 1.0))
        // Whether the cluster contains light sources or not is also determined after the hierarchy is constructed
        GalerkinElement.numberOfClusters++;
    }

    /** Makes the views of the colour cells of the row, in the table of the handle */
    private makeViews(): void {
        const offset = this.tableRef.getCoefficientOffset(this.number);
        const count = this.tableRef.getCoefficientsPerElement();
        this.radianceViews = GalerkinElement.makeViewsOf(this.tableRef.getRadianceCells(this.number), offset, count);
        this.receivedRadianceViews = GalerkinElement.makeViewsOf(
            this.tableRef.getReceivedRadianceCells(this.number),
            offset,
            count,
        );
        this.unShotRadianceViews = null;
        const colorOffset = this.tableRef.getColorOffset(this.number);
        this.edView = new ColorRgbCell(this.tableRef.getEdCells(this.number), colorOffset);
        this.rdView = new ColorRgbCell(this.tableRef.getRdCells(this.number), colorOffset);
    }

    /**
    ATTACHED handle (see the constructor): a regular sub-element of the owner's
    table, read from the columns. Its id is its number + 1 (the id the owner
    gives every element of a solve, whose numbers are given in the order of the
    elements); the worker uses ids only to tell elements apart
    */
    private attachFromColumns(): void {
        this.id = this.number + 1;
        /// ARENA: result of `GalerkinElementTable.getElement`; valid in this function
        const parentRef = this.tableRef.getElement(this.tableRef.getParent(this.number));
        const childNumber = this.getChildNumber();
        if (parentRef === null || childNumber < 0 || childNumber > 3) {
            VsdkLogger.reportMessage(
                this,
                VsdkLogger.FATAL_ERROR,
                "GalerkinElement::attachFromColumns",
                "Only regular sub-elements are attached on demand",
            );
        }
        this.parentRef = parentRef;
        this.faceIndex = parentRef!.faceIndex;
        this.transformToParent =
            this.getFace().getNumberOfVertices() === 3
                ? GalerkinElement.triangleToParentTransformMatrix[childNumber]!
                : GalerkinElement.quadToParentTransformMatrix[childNumber]!;
    }

    /**
    TypeScript, parallel Jacobi worker, ATTACHED_TOP_OR_CLUSTER handle of a
    top-level element: the id the owner gave it and its face
    */
    public attachTopLevel(inId: number, inFaceIndex: number): void {
        this.id = inId;
        this.faceIndex = inFaceIndex;
        this.node = -1;
    }

    /**
    TypeScript, parallel Jacobi worker, ATTACHED_TOP_OR_CLUSTER handle of a
    cluster element: the id the owner gave it and its node
    */
    public attachCluster(inId: number, inNode: number): void {
        this.id = inId;
        this.faceIndex = -1;
        this.node = inNode;
    }

    /**
    TypeScript, parallel Jacobi worker: the parent reference from the parent
    column (the parent's handle must exist), nothing written
    */
    public attachParentFromColumn(): void {
        const parentNumber = this.tableRef.getParent(this.number);
        this.parentRef = parentNumber < 0 ? null : this.tableRef.getElement(parentNumber);
    }

    private static makeViewsOf(cells: Float64Array, offset: number, count: number): ColorRgbCell[] {
        const views: ColorRgbCell[] = new Array<ColorRgbCell>(count);
        for (let i = 0; i < count; i++) {
            views[i] = new ColorRgbCell(cells, offset + 3 * i);
        }
        return views;
    }

    /** Number (row) of the element in the GalerkinElementTable of its state */
    public getNumber(): number {
        return this.number;
    }

    /**
    What the C++ destructor does to the tables of the solve: gives back the rows
    of the links kept with the element, destroys the regular sub-elements and
    releases its row of the element table, and decrements the element
    counters. TypeScript adaptation: the objects themselves are left to the
    garbage collector
    */
    public destroy(): void {
        for (let i = 0; i < this.getNumberOfInteractions(); i++) {
            Interaction.release(this.getInteraction(i));
        }
        this.linkListsRef!.release(this.number);

        const regularSubElements = this.getRegularSubElements();
        if (regularSubElements !== null) {
            for (let i = 0; i < 4; i++) {
                /// BORROW: element of `regularSubElements`; valid in this function
                const childRef = regularSubElements[i];
                if (childRef !== undefined && childRef !== null) {
                    childRef.destroy();
                }
            }
        }

        const cluster = this.isCluster();
        this.tableRef.release(this.number);
        GalerkinElement.numberOfElements--;
        if (cluster) {
            GalerkinElement.numberOfClusters--;
        }
    }

    public static getNumberOfElements(): number {
        return GalerkinElement.numberOfElements;
    }

    public static getNumberOfClusters(): number {
        return GalerkinElement.numberOfClusters;
    }

    public static getNumberOfSurfaceElements(): number {
        return GalerkinElement.numberOfElements - GalerkinElement.numberOfClusters;
    }

    /** The top-level element of a face; a missing element is a fatal error */
    /// BORROW: `galerkinStateRef`: valid during the call
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public static fromFaceIndex(galerkinStateRef: GalerkinState, faceIndex: number): GalerkinElement {
        /// BORROW: result of `GalerkinState.topLevelElementOrNull`; valid in this function
        const elementRef = galerkinStateRef.topLevelElementOrNull(faceIndex);
        if (elementRef === null) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "GalerkinElement::fromFaceIndex",
                "Trying to access as GalerkinElement on a face without element",
            );
        }
        return elementRef!;
    }

    public static initializeBasis(): void {
        const quadrilateralRule = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT);
        const triangleRule = new TriangleCubatureRule(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT);
        GalerkinBasis.computeRegularFilterCoefficients(
            GalerkinBasis.mutableBasisForVertexCount(4),
            GalerkinElement.quadToParentTransformMatrix,
            quadrilateralRule,
        );
        GalerkinBasis.computeRegularFilterCoefficients(
            GalerkinBasis.mutableBasisForVertexCount(3),
            GalerkinElement.triangleToParentTransformMatrix,
            triangleRule,
        );
    }

    public regularSubDivide(epsilon: number): void {
        this.subdivide(this.tableRef, GalerkinElement.COMMITTED, epsilon);
    }

    /**
    TypeScript, parallel Jacobi refinement phase: the same regular subdivision,
    with the children made UNCOMMITTED in the scratch table of the thread, and
    only the handle of this element pointing at them (no column of its table
    changes); the commit makes the committed ones in the serial order
    */
    /// BORROW: `scratchRef`: valid during the call
    public regularSubDivideUncommitted(scratchRef: GalerkinElementTable, epsilon: number): void {
        this.subdivide(scratchRef, GalerkinElement.UNCOMMITTED, epsilon);
    }

    /// BORROW: `childTableRef`: valid during the call
    private subdivide(childTableRef: GalerkinElementTable, mode: number, epsilon: number): void {
        if (this.isCluster()) {
            VsdkLogger.reportMessage(
                this,
                VsdkLogger.FATAL_ERROR,
                "galerkinElementRegularSubDivide",
                "Cannot regularly subdivide cluster elements",
            );
        }

        if (this.getRegularSubElements() !== null) {
            return;
        }

        const children: Array<GalerkinElement | null> = new Array<GalerkinElement | null>(4).fill(null);
        const triangle = this.getFace().getNumberOfVertices() === 3;
        // The four children have consecutive numbers
        const firstChildNumber = childTableRef.reserve(4);
        for (let i = 0; i < 4; i++) {
            /// OWN: kept in `children`
            const child = new GalerkinElement(this.galerkinStateRef, firstChildNumber + i, childTableRef, mode);
            child.faceIndex = this.faceIndex;
            child.setParent(this);
            child.setTransformToParent(
                triangle
                    ? GalerkinElement.triangleToParentTransformMatrix[i]!
                    : GalerkinElement.quadToParentTransformMatrix[i]!,
            );
            child.setArea(0.25 * this.getArea()); // Uniform mapping is always used
            child.setBlockerSize(2.0 * Math.sqrt(child.getArea() / Math.PI));
            child.setChildNumber(i);
            child.reAllocCoefficients();
            GalerkinBasis.push(this, this.getRadiance(), child, child.getRadiance(), epsilon);
            child.setPotential(this.getPotential());
            child.setDirectPotential(this.getDirectPotential());
            if (this.galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
                GalerkinBasis.push(this, this.getUnShotRadiance(), child, child.getUnShotRadiance(), epsilon);
                child.setUnShotPotential(this.getUnShotPotential());
            }
            child.setFlags(child.getFlags() | (this.getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK));
            child.setRd(this.getRd());
            child.setEd(this.getEd());
            children[i] = child;
        }
        if (mode === GalerkinElement.UNCOMMITTED) {
            this.regularSubElements = children;
        } else {
            this.setRegularSubElements(children);
        }
    }

    /// BORROW: `uRef`, `vRef`: valid during the call
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    private regularSubElementAtPoint(uRef: number[], vRef: number[]): GalerkinElement {
        if (this.isCluster() || this.getRegularSubElements() === null || uRef === null || vRef === null) {
            return this;
        }

        // Have a look at the drawings above to understand what is done exactly
        /// BORROW: element of `getRegularSubElements()`; valid in this function
        let childElementRef: GalerkinElement | null;
        const uu = uRef[0] ?? 0.0;
        const vv = vRef[0] ?? 0.0;
        switch (this.getFace().getNumberOfVertices()) {
            case 3:
                if (uu + vv <= 0.5) {
                    childElementRef = this.getRegularSubElements()![0] ?? null;
                    uRef[0] = uu * 2.0;
                    vRef[0] = vv * 2.0;
                } else if (uu > 0.5) {
                    childElementRef = this.getRegularSubElements()![1] ?? null;
                    uRef[0] = (uu - 0.5) * 2.0;
                    vRef[0] = vv * 2.0;
                } else if (vv > 0.5) {
                    childElementRef = this.getRegularSubElements()![2] ?? null;
                    uRef[0] = uu * 2.0;
                    vRef[0] = (vv - 0.5) * 2.0;
                } else {
                    childElementRef = this.getRegularSubElements()![3] ?? null;
                    uRef[0] = (0.5 - uu) * 2.0;
                    vRef[0] = (0.5 - vv) * 2.0;
                }
                break;
            case 4:
                if (vv <= 0.5) {
                    if (uu < 0.5) {
                        childElementRef = this.getRegularSubElements()![0] ?? null;
                        uRef[0] = uu * 2.0;
                    } else {
                        childElementRef = this.getRegularSubElements()![1] ?? null;
                        uRef[0] = (uu - 0.5) * 2.0;
                    }
                    vRef[0] = vv * 2.0;
                } else {
                    if (uu < 0.5) {
                        childElementRef = this.getRegularSubElements()![2] ?? null;
                        uRef[0] = uu * 2.0;
                    } else {
                        childElementRef = this.getRegularSubElements()![3] ?? null;
                        uRef[0] = (uu - 0.5) * 2.0;
                    }
                    vRef[0] = (vv - 0.5) * 2.0;
                }
                break;
            default:
                return this;
        }

        if (childElementRef !== null) {
            return childElementRef;
        }
        return this;
    }

    /// BORROW: `uRef`, `vRef`: valid during the call
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public regularLeafAtPoint(uRef: number[], vRef: number[]): GalerkinElement {
        /// BORROW: this object, result of `GalerkinElement.regularSubElementAtPoint`; valid in this function
        let leafRef: GalerkinElement = this;
        while (leafRef.getRegularSubElements() !== null) {
            leafRef = leafRef.regularSubElementAtPoint(uRef, vRef);
        }
        return leafRef;
    }

    /// BORROW: `pRef`: valid during the call
    public vertices(pRef: Vector3Dd[] | null): number {
        if (pRef === null) {
            return 0;
        }

        if (this.isCluster()) {
            const boundingBox = this.bounds(AxisAlignedBoundingBox.empty());
            boundingBox.corners(pRef);
            return 8;
        }

        const face = this.getFace();
        const topTrans = this.topTransform();
        let uv: Vector2Dd;

        uv = new Vector2Dd(0.0, 0.0);
        if (topTrans !== null) {
            uv = topTrans.transformPoint(uv);
        }
        pRef[0] = face.uniformPointAt(uv.x(), uv.y());

        uv = new Vector2Dd(1.0, 0.0);
        if (topTrans !== null) {
            uv = topTrans.transformPoint(uv);
        }
        pRef[1] = face.uniformPointAt(uv.x(), uv.y());

        if (face.getNumberOfVertices() === 4) {
            uv = new Vector2Dd(1.0, 1.0);
            if (topTrans !== null) {
                uv = topTrans.transformPoint(uv);
            }
            pRef[2] = face.uniformPointAt(uv.x(), uv.y());

            uv = new Vector2Dd(0.0, 1.0);
            if (topTrans !== null) {
                uv = topTrans.transformPoint(uv);
            }
            pRef[3] = face.uniformPointAt(uv.x(), uv.y());
        } else {
            uv = new Vector2Dd(0.0, 1.0);
            if (topTrans !== null) {
                uv = topTrans.transformPoint(uv);
            }
            pRef[2] = face.uniformPointAt(uv.x(), uv.y());
            if (pRef.length > 3) {
                pRef[3] = new Vector3Dd(0.0, 0.0, 0.0);
            }
        }

        return face.getNumberOfVertices();
    }

    /**
    Evaluates the radiance of a surface element at its vertices, in the order of
    vertices(), adding the ambient term when the state uses ambient radiance.
    Returns the number of vertices: 3 or 4
    */
    /// BORROW: `radiancesRef`: valid during the call
    public vertexRadiances(radiancesRef: ColorRgbMutable[]): number {
        const numberOfVertices = this.getFace().getNumberOfVertices();

        if (numberOfVertices === 3) {
            radiancesRef[0] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 0.0, 0.0);
            radiancesRef[1] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 1.0, 0.0);
            radiancesRef[2] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 0.0, 1.0);
        } else {
            radiancesRef[0] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 0.0, 0.0);
            radiancesRef[1] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 1.0, 0.0);
            radiancesRef[2] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 1.0, 1.0);
            radiancesRef[3] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 0.0, 1.0);
        }

        if (this.galerkinStateRef.getUseAmbientRadiance() !== 0) {
            const reflectivity = this.galerkinStateRef.getFaces()!.getRd(this.faceIndex);
            const ambientRadiance = this.galerkinStateRef.getAmbientRadiance();
            const ambient = new ColorRgbMutable(
                reflectivity.getR() * ambientRadiance.getRed(),
                reflectivity.getG() * ambientRadiance.getGreen(),
                reflectivity.getB() * ambientRadiance.getBlue(),
            );
            for (let i = 0; i < numberOfVertices; i++) {
                radiancesRef[i]!.add(radiancesRef[i]!, ambient);
            }
        }

        return numberOfVertices;
    }

    /**
    Computes a bounding box for the element: the box of its node for a
    cluster, else the given box enlarged with the element vertices. C++
    updates the box through its pointer; the immutable box of the TypeScript
    port is passed in and returned
    */
    /// BORROW: `boundingBoxRef`: can be returned to the caller
    /// BORROW (return): result of `GalerkinElement.getClusterBounds`, parameter `boundingBoxRef`
    public bounds(boundingBoxRef: AxisAlignedBoundingBox): AxisAlignedBoundingBox {
        if (this.isCluster()) {
            return this.getClusterBounds();
        }

        const p: QuadPoints = [new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()];
        const numberOfVertices = this.vertices(p);
        for (let i = 0; i < numberOfVertices; i++) {
            boundingBoxRef = boundingBoxRef.expandedBy(p[i]!);
        }
        return boundingBoxRef;
    }

    public midPoint(): Vector3Dd {
        if (this.isCluster()) {
            return this.getClusterBounds().centroid();
        }

        const p: OctPoints = [
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
        ];
        const numberOfVertices = this.vertices(p);
        let c = new Vector3Dd();
        for (let i = 0; i < numberOfVertices; i++) {
            c = c.add(p[i]!);
        }
        if (numberOfVertices > 0) {
            c = c.multiply(1.0 / numberOfVertices);
        }
        return c;
    }

    /**
    Polygon (ends of a shaft) of a surface element: the plane of its face and
    its vertices. Cannot be used for clusters
    */
    /// BORROW: `polygonRef`: valid during the call
    public initPolygon(polygonRef: ShaftPolygon): void {
        if (this.isCluster()) {
            VsdkLogger.reportMessage(
                this,
                VsdkLogger.FATAL_ERROR,
                "galerkinElementPolygon",
                "Cannot use this function for cluster elements",
            );
        }

        const face = this.getFace();
        polygonRef.setPlane(face.getNormal(), face.getPlaneConstant());
        const p: QuadPoints = [new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()];
        const numberOfVertices = this.vertices(p);
        polygonRef.setVertices(p, numberOfVertices);
    }

    public reAllocCoefficients(): void {
        let localBasisSize: number;

        if (this.isCluster()) {
            localBasisSize = 1;
        } else {
            switch (this.galerkinStateRef.getBasisType()) {
                case GalerkinBasisType.GALERKIN_CONSTANT:
                    localBasisSize = 1;
                    break;
                case GalerkinBasisType.GALERKIN_LINEAR:
                    localBasisSize = 3;
                    break;
                case GalerkinBasisType.GALERKIN_QUADRATIC:
                    localBasisSize = 6;
                    break;
                case GalerkinBasisType.GALERKIN_CUBIC:
                    localBasisSize = 10;
                    break;
                default:
                    localBasisSize = 0;
                    VsdkLogger.reportMessage(
                        this,
                        VsdkLogger.FATAL_ERROR,
                        "galerkinElementReAllocCoefficients",
                        "Invalid basis type " + this.galerkinStateRef.getBasisType(),
                    );
            }
        }

        if (localBasisSize > this.tableRef.getCoefficientsPerElement()) {
            VsdkLogger.reportMessage(
                this,
                VsdkLogger.FATAL_ERROR,
                "reAllocCoefficients",
                "More radiance coefficients than the element table holds",
            );
        }

        const keptBasisSize = Math.min(this.getBasisSize(), localBasisSize);

        GalerkinElement.clearCoefficients(this.radianceViews, keptBasisSize, localBasisSize);
        GalerkinElement.clearCoefficients(this.receivedRadianceViews, keptBasisSize, localBasisSize);

        if (this.galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
            if (this.isCluster()) {
                // A new cleared array, as the previous one was replaced by a cleared one
                this.tableRef.setHasUnShotRadiance(this.number, false);
                this.tableRef.setHasUnShotRadiance(this.number, true);
            } else if (this.getUnShotRadiance() !== null) {
                GalerkinElement.clearCoefficients(this.getUnShotRadiance()!, keptBasisSize, localBasisSize);
            } else {
                this.tableRef.setHasUnShotRadiance(this.number, true);
                // While a top-level element is being constructed it is not in the
                // state's element table yet, and it is its face's top-level element
                // (a face without material has a black Ed)
                /// BORROW: this object, result of `GalerkinState.topLevelElement`; valid in this function
                const topLevelElementRef =
                    this.getParent() === null ? this : this.galerkinStateRef.topLevelElement(this.faceIndex);
                const ed = topLevelElementRef.getEd();
                this.getUnShotRadiance()![0]!.set(ed.getRed(), ed.getGreen(), ed.getBlue()); // C++: getUnShotRadiance()[0] = topLevelElement->getEd()
            }
        } else {
            this.tableRef.setHasUnShotRadiance(this.number, false);
        }

        this.setBasisSize(localBasisSize);
        if (this.getBasisUsed() > this.getBasisSize()) {
            this.setBasisUsed(this.getBasisSize());
        }
    }

    /** C++ ColorRgbMath::arrayClear(coefficients + from, to - from) */
    private static clearCoefficients(coefficients: ColorRgbMutable[], from: number, to: number): void {
        for (let i = from; i < to; i++) {
            coefficients[i]!.clear();
        }
    }

    // Element data kept in the table
    /** The view of the Ed cells of the row (setEd copies into them) */
    public getEd(): ColorRgbMutable {
        return this.edView;
    }

    public setEd(value: ColorRgbMutable): void {
        this.tableRef.setEd(this.number, value);
    }

    /** The view of the Rd cells of the row (setRd copies into them) */
    public getRd(): ColorRgbMutable {
        return this.rdView;
    }

    public setRd(value: ColorRgbMutable): void {
        this.tableRef.setRd(this.number, value);
    }

    /** Radiance coefficients, in the table: coefficientsPerElement views, of which the basis size are in use */
    /// BORROW (return): attribute `radianceViews`
    public getRadiance(): ColorRgbMutable[] {
        return this.radianceViews;
    }

    /// BORROW (return): attribute `receivedRadianceViews`
    public getReceivedRadiance(): ColorRgbMutable[] {
        return this.receivedRadianceViews;
    }

    /** Un-shot radiance coefficients, or null when the row has none */
    /// BORROW (return): attribute `unShotRadianceViews`
    public getUnShotRadiance(): ColorRgbMutable[] | null {
        const cells = this.tableRef.getUnShotRadianceCells(this.number);
        if (cells === null) {
            return null;
        }
        if (this.unShotRadianceViews === null || this.unShotRadianceViews[0]!.getCells() !== cells) {
            // The un-shot column of the chunk exists from the first row that asked for it on
            this.unShotRadianceViews = GalerkinElement.makeViewsOf(
                cells,
                this.tableRef.getCoefficientOffset(this.number),
                this.tableRef.getCoefficientsPerElement(),
            );
        }
        return this.unShotRadianceViews;
    }

    /** Whether the row has un-shot radiance (see GalerkinElementTable.setHasUnShotRadiance) */
    public hasUnShotRadiance(): boolean {
        return this.tableRef.hasUnShotRadiance(this.number);
    }

    public getArea(): number {
        return this.tableRef.getArea(this.number);
    }

    public setArea(value: number): void {
        this.tableRef.setArea(this.number, value);
    }

    public getFlags(): number {
        return this.tableRef.getFlags(this.number);
    }

    public setFlags(value: number): void {
        this.tableRef.setFlags(this.number, value);
    }

    public isCluster(): boolean {
        return (this.tableRef.getFlags(this.number) & GalerkinElementFlags.IS_CLUSTER_MASK) !== 0;
    }

    public getId(): number {
        return this.id;
    }

    public setId(value: number): void {
        this.id = value;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getParent(): GalerkinElement | null {
        return this.parentRef;
    }

    /** Sets the parent reference and the parent number column */
    /// ARENA: `valueRef`: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public setParent(valueRef: GalerkinElement | null): void {
        this.parentRef = valueRef;
        this.tableRef.setParent(this.number, valueRef === null ? -1 : valueRef.getNumber());
    }

    /**
    The regular sub-elements. TypeScript, attached handle: made on demand from
    the first regular child column (see GalerkinElementTable.setHandleFactory)
    */
    /// BORROW (return): attribute `regularSubElements`
    public getRegularSubElements(): Array<GalerkinElement | null> | null {
        const own = this.regularSubElements;
        if (own !== null || !this.tableRef.isAttached()) {
            return own;
        }
        const first = this.tableRef.getFirstRegularChild(this.number);
        if (first < 0) {
            return null;
        }
        const children: Array<GalerkinElement | null> = [
            this.tableRef.getElement(first),
            this.tableRef.getElement(first + 1),
            this.tableRef.getElement(first + 2),
            this.tableRef.getElement(first + 3),
        ];
        this.regularSubElements = children;
        this.tableRef.noteMaterialized(this);
        return children;
    }

    /** Sets the children references and the first regular child number column */
    /// OWN: `value`: array and its 4 elements; ownership passes to this element; released with it
    public setRegularSubElements(value: Array<GalerkinElement | null> | null): void {
        this.regularSubElements = value;
        this.tableRef.setFirstRegularChild(this.number, value === null ? -1 : value[0]!.getNumber());
    }

    /**
    TypeScript, parallel Jacobi: forgets the sub-element handles (uncommitted
    ones, or attached ones made on demand), leaving the columns as they are
    */
    public forgetRegularSubElements(): void {
        this.regularSubElements = null;
    }

    /// BORROW (return): attribute `irregularSubElements`
    public getIrregularSubElements(): GalerkinElement[] | null {
        return this.irregularSubElements;
    }

    /// OWN: `value`: list; ownership passes to this element, which must not have another one; released with it
    public setIrregularSubElements(value: GalerkinElement[] | null): void {
        this.irregularSubElements = value;
    }

    public getTransformToParent(): Matrix2x2 | null {
        return this.transformToParent;
    }

    public setTransformToParent(value: Matrix2x2 | null): void {
        this.transformToParent = value;
    }

    /**
    Computes the transform relating a surface element to the top-level element of
    its face by concatenating the up-transforms of the element and of all its
    parent elements. A top-level element needs no transform: null is returned.
    TypeScript: the C++ output parameter is the returned (immutable) transform
    */
    public topTransform(): Matrix2x2 | null {
        if (this.transformToParent === null) {
            return null;
        }
        /// BORROW: this object, attribute `parentRef`; valid in this function
        let windowRef: GalerkinElement | null = this;
        let transform: Matrix2x2 = windowRef.transformToParent!;
        do {
            windowRef = windowRef.parentRef;
            if (windowRef !== null && windowRef.transformToParent !== null) {
                transform = windowRef.transformToParent.multiply(transform);
            }
        } while (windowRef !== null && windowRef.transformToParent !== null);
        return transform;
    }

    /** Number of the parent, or -1 */
    public getParentNumber(): number {
        return this.tableRef.getParent(this.number);
    }

    /** Number of the first of the four (consecutive) regular children, or -1 */
    public getFirstRegularChildNumber(): number {
        return this.tableRef.getFirstRegularChild(this.number);
    }

    // Galerkin data kept in the table
    public getPotential(): number {
        return this.tableRef.getPotential(this.number);
    }

    public setPotential(value: number): void {
        this.tableRef.setPotential(this.number, value);
    }

    public getReceivedPotential(): number {
        return this.tableRef.getReceivedPotential(this.number);
    }

    public setReceivedPotential(value: number): void {
        this.tableRef.setReceivedPotential(this.number, value);
    }

    public getUnShotPotential(): number {
        return this.tableRef.getUnShotPotential(this.number);
    }

    public setUnShotPotential(value: number): void {
        this.tableRef.setUnShotPotential(this.number, value);
    }

    public getDirectPotential(): number {
        return this.tableRef.getDirectPotential(this.number);
    }

    public setDirectPotential(value: number): void {
        this.tableRef.setDirectPotential(this.number, value);
    }

    public getMinimumArea(): number {
        return this.tableRef.getMinimumArea(this.number);
    }

    public setMinimumArea(value: number): void {
        this.tableRef.setMinimumArea(this.number, value);
    }

    public getBlockerSize(): number {
        return this.tableRef.getBlockerSize(this.number);
    }

    public setBlockerSize(value: number): void {
        this.tableRef.setBlockerSize(this.number, value);
    }

    public getNumberOfPatches(): number {
        return this.tableRef.getNumberOfPatches(this.number);
    }

    public setNumberOfPatches(value: number): void {
        this.tableRef.setNumberOfPatches(this.number, value);
    }

    public getChildNumber(): number {
        return this.tableRef.getChildNumber(this.number);
    }

    public setChildNumber(value: number): void {
        this.tableRef.setChildNumber(this.number, value);
    }

    public getBasisSize(): number {
        return this.tableRef.getBasisSize(this.number);
    }

    public setBasisSize(value: number): void {
        this.tableRef.setBasisSize(this.number, value);
    }

    public getBasisUsed(): number {
        return this.tableRef.getBasisUsed(this.number);
    }

    public setBasisUsed(value: number): void {
        this.tableRef.setBasisUsed(this.number, value);
    }

    // The links of the element: its list in the GalerkinLinkListTable of the
    // state (link rows of its GalerkinLinkTable)
    public getNumberOfInteractions(): number {
        return this.linkListsRef!.getSize(this.number);
    }

    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public getInteraction(index: number): Interaction {
        return this.galerkinStateRef.getLinks().getLink(this.linkListsRef!.get(this.number, index));
    }

    /** Appends the link to the list */
    /// BORROW: `linkRef`: valid during the call
    public addInteraction(linkRef: Interaction): void {
        this.linkListsRef!.add(this.number, linkRef.getRow());
    }

    /** Replaces the link at the index */
    /// BORROW: `linkRef`: valid during the call
    public setInteraction(index: number, linkRef: Interaction): void {
        this.linkListsRef!.set(this.number, index, linkRef.getRow());
    }

    /** Removes the links from the index on (only shrinks) */
    public truncateInteractions(size: number): void {
        this.linkListsRef!.truncate(this.number, size);
    }

    /// BORROW (return): attribute `galerkinStateRef`
    public getGalerkinState(): GalerkinState {
        return this.galerkinStateRef;
    }

    /** The face of a surface element in the face table of the state, -1 for a cluster */
    public getFaceIndex(): number {
        return this.faceIndex;
    }

    /** The geometry of the face of a surface element (its row of the face table) */
    public getFace(): PlanarFace {
        return this.galerkinStateRef.getFaces()!.getFace(this.faceIndex);
    }

    /** The node of a cluster element in the geometry table of the state, -1 for a surface element */
    public getNode(): number {
        return this.node;
    }

    /** The bounding box of the node of a cluster element */
    public getClusterBounds(): AxisAlignedBoundingBox {
        return this.galerkinStateRef.getGeometries()!.getBounds(this.node);
    }
}
