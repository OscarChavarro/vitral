import type { WorkerTransferValue } from "../../../../../../java/concurrent/WorkerProtocol.js";
import { ColorRgb } from "../../../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../../../common/linealAlgebra/Vector3Dd.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { SharedArrayAllocator } from "../../../../common/memoryManagement/SharedArrayAllocator.js";
import { SharedRegion } from "../../../../common/memoryManagement/SharedRegion.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { PlanarFace } from "../../../../environment/geometry/element/PlanarFace.js";
import { GalerkinDirectPotentials } from "../hierarchicalModel/GalerkinDirectPotentials.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import type { GalerkinElementTable } from "../hierarchicalModel/GalerkinElementTable.js";
import { GalerkinFaceTable } from "../hierarchicalModel/GalerkinFaceTable.js";
import { GalerkinGeometryNodeKind } from "../hierarchicalModel/GalerkinGeometryNodeKind.js";
import { GalerkinGeometryTable } from "../hierarchicalModel/GalerkinGeometryTable.js";
import type { GalerkinLinkListTable } from "../hierarchicalModel/GalerkinLinkListTable.js";
import type { GalerkinLinkTable } from "../hierarchicalModel/GalerkinLinkTable.js";
import { GalerkinRadiometry } from "../hierarchicalModel/GalerkinRadiometry.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { GalerkinCandidateList } from "../shaftCulling/GalerkinCandidateList.js";
import type { GalerkinVisibilityQuery } from "../shaftCulling/GalerkinVisibilityQuery.js";

/**
What a parallel Jacobi worker receives once, with the first table layout
(see RefinementWorkers), instead of initializing the solve: the description
of the host's visibility query (GalerkinVisibilityQuery.describeForWorkers),
the options of the Galerkin state, its face and geometry tables and
radiometry, and the bindings of the elements the initialization made (the
top-level element of every face and the cluster element of every node).
*/
export interface RefinementWorkerInputData {
    readonly [key: string]: WorkerTransferValue;
    readonly visibility: WorkerTransferValue;
    readonly epsilon: number; // The main thread's tolerance
    readonly options: { readonly [key: string]: number | boolean | string | number[] };
    // The face table, by face index: vertex count, positions (4 vertices of 3
    // components per face), Rd and Ed (3 components), light source flag, twin
    readonly faceVertices: Int32Array;
    readonly facePositions: Float64Array;
    readonly faceRd: Float64Array;
    readonly faceEd: Float64Array;
    readonly faceLightSource: Int32Array;
    readonly faceTwin: Int32Array;
    readonly faceOrder: Int32Array; // Face indices in the order of getFaceInOrder
    // The geometry table, by node: kind, bounded flag, bounds (minimum then
    // maximum corner), face interval and items
    readonly nodeKind: Int32Array;
    readonly nodeBounded: Int32Array;
    readonly nodeBounds: Float64Array;
    readonly nodeFirstFace: Int32Array;
    readonly nodeLastFace: Int32Array;
    readonly nodeFirstItem: Int32Array;
    readonly nodeNumberOfItems: Int32Array;
    readonly nodeItems: Int32Array;
    readonly clusterRoot: number;
    readonly sceneWorld: Int32Array;
    // The radiometry: total area, then the maximum self emitted radiance and
    // power and the estimated average radiance (3 components each)
    readonly radiometry: Float64Array;
    readonly faceElements: Int32Array; // Element number of the top-level element of each face, -1 for none
    readonly faceElementIds: Int32Array;
    readonly clusterElements: Int32Array; // Element numbers of the clusters
    readonly clusterElementIds: Int32Array;
    readonly clusterNodes: Int32Array; // Node of the geometry table of each cluster
    readonly clusterFirstChildren: Int32Array; // Into clusterChildren
    readonly clusterChildCounts: Int32Array; // -1 for no list
    readonly clusterChildren: Int32Array; // Element numbers of the irregular sub-elements
    readonly topCluster: number; // Element number, or -1
}

/**
Makes a worker's visibility query from the description its host query gave
(GalerkinVisibilityQuery.describeForWorkers); given by the worker module of
the application to RefinementWorkerRuntime.run
*/
export type GalerkinVisibilityRestorer = (description: WorkerTransferValue, epsilon: number) => GalerkinVisibilityQuery;

/** A worker's Galerkin state, over the attached tables */
export interface RefinementWorkerSetup {
    readonly galerkinState: GalerkinState;
    readonly epsilon: number; // The main thread's tolerance
    // Kept alive with the state, which does not own them
    readonly faces: GalerkinFaceTable;
    readonly geometries: GalerkinGeometryTable;
    readonly clusterWorld: GalerkinCandidateList;
    readonly sceneWorld: GalerkinCandidateList;
    readonly visibility: GalerkinVisibilityQuery;
    readonly directPotentials: GalerkinDirectPotentials;
}

/**
Capture (main thread) and restore (worker) of the RefinementWorkerInputData
(step 10 of `doc/typeScriptSharedMemoryAllocationPlan.md`). TypeScript
adaptation, without C++ counterpart (C++ threads share one heap).

The worker's handles of the elements of the initialization are
GalerkinElement.ATTACHED_TOP_OR_CLUSTER handles, made once, with the ids the
main thread gave them; all the other elements (the regular sub-elements) get
ATTACHED handles on demand, from their parents.
*/
export class RefinementWorkerInput {
    // Vertices of a face of the face table: a triangle or a quadrilateral
    private static readonly MAXIMUM_FACE_VERTICES = 4;

    private constructor() {}

    /** Main thread, first parallel Jacobi iteration: the input of the workers */
    public static capture(galerkinState: GalerkinState, epsilon: number): RefinementWorkerInputData {
        const visibility = galerkinState.getVisibility();
        const visibilityDescription = visibility === null ? null : visibility.describeForWorkers(epsilon);
        if (visibilityDescription === null) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "RefinementWorkerInput::capture",
                "The visibility query of the host can not be described for the workers",
            );
        }
        const allocator = new SharedArrayAllocator(new SharedRegion());
        const maximumVertices = RefinementWorkerInput.MAXIMUM_FACE_VERTICES;

        // The face table
        const faces = galerkinState.getFaces()!;
        const numberOfFaces = faces.getNumberOfFaces();
        const faceVertices = allocator.allocateInt32(numberOfFaces);
        const facePositions = allocator.allocateFloat64(3 * maximumVertices * numberOfFaces);
        const faceRd = allocator.allocateFloat64(3 * numberOfFaces);
        const faceEd = allocator.allocateFloat64(3 * numberOfFaces);
        const faceLightSource = allocator.allocateInt32(numberOfFaces);
        const faceTwin = allocator.allocateInt32(numberOfFaces);
        for (let f = 0; f < numberOfFaces; f++) {
            const face = faces.getFace(f);
            faceVertices[f] = face.getNumberOfVertices();
            for (let i = 0; i < face.getNumberOfVertices(); i++) {
                const position = face.getPosition(i);
                const k = 3 * (maximumVertices * f + i);
                facePositions[k] = position.x();
                facePositions[k + 1] = position.y();
                facePositions[k + 2] = position.z();
            }
            RefinementWorkerInput.putColor(faceRd, f, faces.getRd(f));
            RefinementWorkerInput.putColor(faceEd, f, faces.getEd(f));
            faceLightSource[f] = faces.isLightSource(f) ? 1 : 0;
            faceTwin[f] = faces.getTwin(f);
        }
        const faceOrder = allocator.allocateInt32(faces.getNumberOfOrderedFaces());
        for (let k = 0; k < faces.getNumberOfOrderedFaces(); k++) {
            faceOrder[k] = faces.getFaceInOrder(k);
        }

        // The geometry table
        const geometries = galerkinState.getGeometries()!;
        const numberOfNodes = geometries.getNumberOfNodes();
        const nodeKind = allocator.allocateInt32(numberOfNodes);
        const nodeBounded = allocator.allocateInt32(numberOfNodes);
        const nodeBounds = allocator.allocateFloat64(6 * numberOfNodes);
        const nodeFirstFace = allocator.allocateInt32(numberOfNodes);
        const nodeLastFace = allocator.allocateInt32(numberOfNodes);
        const nodeFirstItem = allocator.allocateInt32(numberOfNodes);
        const nodeNumberOfItems = allocator.allocateInt32(numberOfNodes);
        let numberOfItems = 0;
        for (let n = 0; n < numberOfNodes; n++) {
            numberOfItems += geometries.getNumberOfItems(n);
        }
        const nodeItems = allocator.allocateInt32(numberOfItems);
        let item = 0;
        for (let n = 0; n < numberOfNodes; n++) {
            nodeKind[n] = geometries.getKind(n);
            nodeBounded[n] = geometries.isBounded(n) ? 1 : 0;
            const bounds = geometries.getBounds(n);
            for (let axis = 0; axis < 3; axis++) {
                nodeBounds[6 * n + axis] = bounds.getMin().component(axis);
                nodeBounds[6 * n + 3 + axis] = bounds.getMax().component(axis);
            }
            nodeFirstFace[n] = geometries.getFirstFace(n);
            nodeLastFace[n] = geometries.getLastFace(n);
            nodeFirstItem[n] = item;
            nodeNumberOfItems[n] = geometries.getNumberOfItems(n);
            for (let i = 0; i < geometries.getNumberOfItems(n); i++) {
                nodeItems[item++] = geometries.getItem(n, i);
            }
        }
        const sceneWorldNodes = geometries.getSceneWorld();
        const sceneWorld = allocator.allocateInt32(sceneWorldNodes.length);
        for (let i = 0; i < sceneWorldNodes.length; i++) {
            sceneWorld[i] = sceneWorldNodes[i]!;
        }

        // The radiometry
        const summary = galerkinState.getRadiometry();
        const radiometry = allocator.allocateFloat64(10);
        radiometry[0] = summary.getTotalArea();
        RefinementWorkerInput.putColorAt(radiometry, 1, summary.getMaxSelfEmittedRadiance());
        RefinementWorkerInput.putColorAt(radiometry, 4, summary.getMaxSelfEmittedPower());
        RefinementWorkerInput.putColorAt(radiometry, 7, summary.getEstimatedAverageRadiance());

        // The top-level elements, by face index
        const faceElements = allocator.allocateInt32(numberOfFaces);
        const faceElementIds = allocator.allocateInt32(numberOfFaces);
        for (let f = 0; f < numberOfFaces; f++) {
            const element = galerkinState.topLevelElementOrNull(f);
            faceElements[f] = element === null ? -1 : element.getNumber();
            faceElementIds[f] = element === null ? 0 : element.getId();
        }

        // The clusters, from the top cluster down, children first
        const clusters: GalerkinElement[] = [];
        const visit = (cluster: GalerkinElement): void => {
            const children = cluster.getIrregularSubElements();
            for (let i = 0; children !== null && i < children.length; i++) {
                const child = children[i]!;
                if (child.isCluster()) {
                    visit(child);
                }
            }
            clusters.push(cluster);
        };
        const topCluster = galerkinState.getTopCluster();
        if (topCluster !== null && topCluster.isCluster()) {
            visit(topCluster);
        }
        const numberOfClusters = clusters.length;
        let numberOfChildren = 0;
        for (let c = 0; c < numberOfClusters; c++) {
            const children = clusters[c]!.getIrregularSubElements();
            numberOfChildren += children === null ? 0 : children.length;
        }
        const clusterElements = allocator.allocateInt32(numberOfClusters);
        const clusterElementIds = allocator.allocateInt32(numberOfClusters);
        const clusterNodes = allocator.allocateInt32(numberOfClusters);
        const clusterFirstChildren = allocator.allocateInt32(numberOfClusters);
        const clusterChildCounts = allocator.allocateInt32(numberOfClusters);
        const clusterChildren = allocator.allocateInt32(numberOfChildren);
        let k = 0;
        for (let c = 0; c < numberOfClusters; c++) {
            const cluster = clusters[c]!;
            clusterElements[c] = cluster.getNumber();
            clusterElementIds[c] = cluster.getId();
            clusterNodes[c] = cluster.getNode();
            const children = cluster.getIrregularSubElements();
            clusterFirstChildren[c] = k;
            clusterChildCounts[c] = children === null ? -1 : children.length;
            for (let i = 0; children !== null && i < children.length; i++) {
                clusterChildren[k++] = children[i]!.getNumber();
            }
        }

        return {
            visibility: visibilityDescription,
            epsilon,
            options: galerkinState.describeOptions(),
            faceVertices,
            facePositions,
            faceRd,
            faceEd,
            faceLightSource,
            faceTwin,
            faceOrder,
            nodeKind,
            nodeBounded,
            nodeBounds,
            nodeFirstFace,
            nodeLastFace,
            nodeFirstItem,
            nodeNumberOfItems,
            nodeItems,
            clusterRoot: geometries.getClusterRoot(),
            sceneWorld,
            radiometry,
            faceElements,
            faceElementIds,
            clusterElements,
            clusterElementIds,
            clusterNodes,
            clusterFirstChildren,
            clusterChildCounts,
            clusterChildren,
            topCluster: topCluster === null ? -1 : topCluster.getNumber(),
        };
    }

    private static putColor(cells: Float64Array, row: number, color: ColorRgb): void {
        RefinementWorkerInput.putColorAt(cells, 3 * row, color);
    }

    private static putColorAt(cells: Float64Array, offset: number, color: ColorRgb): void {
        cells[offset] = color.getR();
        cells[offset + 1] = color.getG();
        cells[offset + 2] = color.getB();
    }

    private static colorAt(cells: Float64Array, offset: number): ColorRgb {
        return new ColorRgb(cells[offset]!, cells[offset + 1]!, cells[offset + 2]!);
    }

    /** Worker: the face table of the main thread's state, rebuilt from the input */
    private static restoreFaces(data: RefinementWorkerInputData): GalerkinFaceTable {
        const faces = new GalerkinFaceTable();
        const maximumVertices = RefinementWorkerInput.MAXIMUM_FACE_VERTICES;
        for (let k = 0; k < data.faceOrder.length; k++) {
            const f = data.faceOrder[k]!;
            const numberOfVertices = data.faceVertices[f]!;
            const positions: Vector3Dd[] = [];
            for (let i = 0; i < numberOfVertices; i++) {
                const p = 3 * (maximumVertices * f + i);
                positions.push(
                    new Vector3Dd(data.facePositions[p]!, data.facePositions[p + 1]!, data.facePositions[p + 2]!),
                );
            }
            faces.addFace(
                f,
                new PlanarFace(numberOfVertices, positions),
                RefinementWorkerInput.colorAt(data.faceRd, 3 * f),
                RefinementWorkerInput.colorAt(data.faceEd, 3 * f),
                data.faceLightSource[f]! !== 0,
                data.faceTwin[f]!,
            );
        }
        return faces;
    }

    /** Worker: the geometry table of the main thread's state, rebuilt from the input */
    private static restoreGeometries(data: RefinementWorkerInputData): GalerkinGeometryTable {
        const geometries = new GalerkinGeometryTable();
        const numberOfNodes = data.nodeKind.length;
        for (let n = 0; n < numberOfNodes; n++) {
            const b = 6 * n;
            const bounds = new AxisAlignedBoundingBox(
                new Vector3Dd(data.nodeBounds[b]!, data.nodeBounds[b + 1]!, data.nodeBounds[b + 2]!),
                new Vector3Dd(data.nodeBounds[b + 3]!, data.nodeBounds[b + 4]!, data.nodeBounds[b + 5]!),
            );
            geometries.addNode(
                data.nodeKind[n]! as GalerkinGeometryNodeKind,
                data.nodeBounded[n]! !== 0,
                bounds,
                data.nodeFirstFace[n]!,
                data.nodeLastFace[n]!,
            );
        }
        for (let n = 0; n < numberOfNodes; n++) {
            const items: number[] = [];
            const first = data.nodeFirstItem[n]!;
            for (let i = 0; i < data.nodeNumberOfItems[n]!; i++) {
                items.push(data.nodeItems[first + i]!);
            }
            if (items.length > 0) {
                geometries.setItems(n, items);
            }
        }
        geometries.setClusterRoot(data.clusterRoot);
        for (let i = 0; i < data.sceneWorld.length; i++) {
            geometries.addToSceneWorld(data.sceneWorld[i]!);
        }
        return geometries;
    }

    /**
    Worker, first table layout: its Galerkin state, over the attached tables
    of the main thread's state, with the visibility query the restorer makes
    from the description of the host's one
    */
    public static restore(
        data: RefinementWorkerInputData,
        elements: GalerkinElementTable,
        links: GalerkinLinkTable,
        lists: GalerkinLinkListTable,
        visibilityRestorer: GalerkinVisibilityRestorer,
    ): RefinementWorkerSetup {
        const faces = RefinementWorkerInput.restoreFaces(data);
        const geometries = RefinementWorkerInput.restoreGeometries(data);
        const visibility = visibilityRestorer(data.visibility, data.epsilon);

        // The occluder candidate lists, as GalerkinSolver builds them
        const clusterWorld = new GalerkinCandidateList();
        const sceneWorld = new GalerkinCandidateList();
        for (let i = 0; i < geometries.getClusterWorld().length; i++) {
            clusterWorld.addNode(geometries.getClusterWorld()[i]!);
        }
        for (let i = 0; i < geometries.getSceneWorld().length; i++) {
            sceneWorld.addNode(geometries.getSceneWorld()[i]!);
        }

        // Only the maxima of the direct potentials are read by the refinement:
        // they come with every iteration (RefinementWorkers)
        const directPotentials = new GalerkinDirectPotentials();
        directPotentials.setNumberOfFaces(faces.getNumberOfFaces());

        const r = data.radiometry;
        const galerkinState = new GalerkinState();
        galerkinState.restoreOptions(data.options);
        galerkinState.setAttachedTables(elements, links, lists);
        galerkinState.setFaces(faces);
        galerkinState.setGeometries(geometries);
        galerkinState.setWorlds(clusterWorld, sceneWorld);
        galerkinState.setVisibility(visibility, visibility.newWorkspace());
        galerkinState.setRadiometry(
            new GalerkinRadiometry(
                r[0]!,
                RefinementWorkerInput.colorAt(r, 1),
                RefinementWorkerInput.colorAt(r, 4),
                RefinementWorkerInput.colorAt(r, 7),
            ),
        );
        galerkinState.setDirectPotentials(directPotentials);
        GalerkinElement.initializeBasis();

        // The handles of the elements of the initialization
        const made: GalerkinElement[] = [];
        const numberOfFaces = data.faceElements.length;
        for (let f = 0; f < numberOfFaces; f++) {
            if (data.faceElements[f]! < 0) {
                continue;
            }
            const element = new GalerkinElement(
                galerkinState,
                data.faceElements[f]!,
                elements,
                GalerkinElement.ATTACHED_TOP_OR_CLUSTER,
            );
            element.attachTopLevel(data.faceElementIds[f]!, f);
            galerkinState.setTopLevelElement(f, element);
            made.push(element);
        }
        const numberOfClusters = data.clusterElements.length;
        const clusters: GalerkinElement[] = [];
        for (let c = 0; c < numberOfClusters; c++) {
            const node = data.clusterNodes[c]!;
            const element = new GalerkinElement(
                galerkinState,
                data.clusterElements[c]!,
                elements,
                GalerkinElement.ATTACHED_TOP_OR_CLUSTER,
            );
            element.attachCluster(data.clusterElementIds[c]!, node);
            galerkinState.setClusterElement(node, element);
            clusters.push(element);
            made.push(element);
        }
        for (let i = 0; i < made.length; i++) {
            made[i]!.attachParentFromColumn();
        }
        for (let c = 0; c < numberOfClusters; c++) {
            const count = data.clusterChildCounts[c]!;
            if (count < 0) {
                continue;
            }
            const first = data.clusterFirstChildren[c]!;
            const children: GalerkinElement[] = [];
            for (let i = 0; i < count; i++) {
                children.push(elements.getElement(data.clusterChildren[first + i]!)!);
            }
            clusters[c]!.setIrregularSubElements(children);
        }
        galerkinState.setTopCluster(data.topCluster < 0 ? null : elements.getElement(data.topCluster));
        return {
            galerkinState,
            epsilon: data.epsilon,
            faces,
            geometries,
            clusterWorld,
            sceneWorld,
            visibility,
            directPotentials,
        };
    }
}
