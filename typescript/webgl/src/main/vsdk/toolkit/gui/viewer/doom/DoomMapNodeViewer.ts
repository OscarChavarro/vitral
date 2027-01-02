import {
    ArrayList,
    BinaryTreeLayout,
    DoomBspPartitionLine,
    DoomBspTree,
    DoomBspTreeSource,
    DoomMapSurfaces,
    DoomViewerPlanView,
    Vector3Dd,
    type Bounds2Di,
    type Camera,
    type ColorRgb,
    type DoomBspNode,
    type DoomMap,
    type DoomMapMedia,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLDoomBspNodeRenderer } from "../../../render/webgl/WebGLDoomBspNodeRenderer.js";
import type { WebGLDoomImageRenderer } from "../../../render/webgl/doom/WebGLDoomImageRenderer.js";
import { WebGLDoomSurfaceListRenderer } from "../../../render/webgl/doom/WebGLDoomSurfaceListRenderer.js";
import { WebSystem } from "../../WebSystem.js";

/**
The nodes of the BSP of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows. It keeps the nodes
of the map as a binary tree (`DoomBspTree`), with its root and its drawing (`BinaryTreeLayout`), and the box of the
vertices of the map (`DoomMap.calculateVertexBounds`), which is the window of the partition lines.

With one node selected it draws the map itself, in two parts: the sub sectors of the subtree of the node
(`DoomBspTree.getSubtreeLeaves`, `DoomMapSurfaces.ofLeaves`) with their surfaces and images and without wires, whatever
the configuration of the viewer says, and the rest of the map (`DoomMapSurfaces.withoutLeaves`) as the configuration
says, which in the plan view of the nodes is only its wires. Over them it draws the figure of the node
(`DoomBspNodePainter`, with `WebGLDoomBspNodeRenderer`): the frames of the boxes of its children, of the colors of
their boxes in the drawing of the tree, its partition line clipped to the box of the vertices (`DoomBspPartitionLine`),
and the arrow of its direction from the square of its origin, over the highest ceiling of the map. With all of them
selected it does the same with the root of the tree, the node where the engine starts to walk the BSP, whose subtree is
the whole map. The number of the root says `(root)`.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map, or the boxes of the
children of the selected node with what is around them.
*/
export class DoomMapNodeViewer {
    /** The distance from the boxes of a node to the side of the box that the view frames, in map units */
    public static readonly NODE_MARGIN = 256.0;
    private static readonly NONE = -2;
    private static readonly ALL = -1;

    private readonly renderer = new WebGLDoomBspNodeRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private map: DoomMap | null = null;
    private media: DoomMapMedia | null = null;
    private images: WebGLDoomImageRenderer | null = null;
    private tree: DoomBspTree | null = null;
    private layout: BinaryTreeLayout | null = null;
    private window: Bounds2Di | null = null;
    /** The height of the plane of the figures: the highest ceiling of the map */
    private height = 0.0;
    private selected = DoomMapNodeViewer.NONE;
    /** The part of the partition line of the drawn node in the window, or null */
    private partition: DoomBspPartitionLine | null = null;
    /** The surfaces of the subtree of the drawn node, and those of the rest of the map, or null */
    private subtree: WebGLDoomSurfaceListRenderer | null = null;
    private rest: WebGLDoomSurfaceListRenderer | null = null;
    /** The renderers of a selection before, whose GPU copies are released with the next frame */
    private stale: WebGLDoomSurfaceListRenderer[] = [];

    /**
    Takes the nodes of a map, none of them selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public setMap(inMap: DoomMap, inMedia: DoomMapMedia, inImages: WebGLDoomImageRenderer): void {
        this.unselectAll();
        this.map = inMap;
        this.media = inMedia;
        this.images = inImages;
        this.tree = new DoomBspTree(inMap.getNodes());
        this.layout = new BinaryTreeLayout(new DoomBspTreeSource(this.tree));
        this.window = inMap.calculateVertexBounds();
        let height = 0.0;
        for (let i = 0; i < inMap.getSectors().size(); i++) {
            const ceiling = inMap.getSectors().get(i).getCeilingHeight();
            height = i === 0 ? ceiling : Math.max(height, ceiling);
        }
        this.height = height;
    }

    /** The tree of the nodes of the map, or null before a map */
    public getTree(): DoomBspTree | null {
        return this.tree;
    }

    public selectAllNodes(): void {
        this.unselectAll();
        this.selected = DoomMapNodeViewer.ALL;
        this.prepareTheDrawnNode();
    }

    /** Selects only a node, by its index among the nodes of the map; an index out of them selects none */
    public selectNode(index: number): void {
        this.unselectAll();
        const tree = this.tree;
        if (tree === null || index < 0 || index >= tree.getNumberOfNodes()) {
            return;
        }
        this.selected = index;
        this.prepareTheDrawnNode();
    }

    /** The partition line and the surfaces of the subtree of the drawn node */
    private prepareTheDrawnNode(): void {
        const index = this.getDrawnIndex();
        const map = this.map;
        if (index < 0 || map === null || this.media === null || this.images === null) {
            return;
        }
        this.partition = DoomBspPartitionLine.clip(this.tree!.getNode(index), this.window!);
        const leaves: ArrayList<number> = this.tree!.getSubtreeLeaves(index);
        this.subtree = new WebGLDoomSurfaceListRenderer(DoomMapSurfaces.ofLeaves(map, this.media, leaves), this.images);
        this.rest = new WebGLDoomSurfaceListRenderer(
            DoomMapSurfaces.withoutLeaves(map, this.media, leaves),
            this.images,
        );
    }

    public unselectAll(): void {
        this.selected = DoomMapNodeViewer.NONE;
        this.partition = null;
        if (this.subtree !== null) {
            this.stale.push(this.subtree);
        }
        if (this.rest !== null) {
            this.stale.push(this.rest);
        }
        this.subtree = null;
        this.rest = null;
    }

    public hasSelection(): boolean {
        return this.selected !== DoomMapNodeViewer.NONE;
    }

    /** Whether a node is drawn, so that this viewer draws the map */
    public drawsTheMap(): boolean {
        return this.subtree !== null && this.rest !== null;
    }

    /** Whether a node, or all of them with -1, is what is selected */
    public isSelected(node: number): boolean {
        return this.hasSelection() && this.selected === (node < 0 ? DoomMapNodeViewer.ALL : node);
    }

    /** The selected node, when there is only one, or null */
    public getSelectedNode(): DoomBspNode | null {
        return this.tree === null || this.selected < 0 ? null : this.tree.getNode(this.selected);
    }

    /**
    The index of the node that is drawn: the selected one, the root of the tree when all of them are selected, or
    NO_NODE
    */
    public getDrawnIndex(): number {
        if (this.tree === null || this.selected === DoomMapNodeViewer.NONE) {
            return DoomBspTree.NO_NODE;
        }
        return this.selected === DoomMapNodeViewer.ALL ? this.tree.getRoot() : this.selected;
    }

    /** Whether a wall of the subtree of the drawn node scrolls */
    public hasScrollingSurfaces(): boolean {
        return this.subtree !== null && this.subtree.hasScrollingSurfaces();
    }

    /** Whether an image of the subtree of the drawn node is animated */
    public hasAnimatedImages(): boolean {
        return this.subtree !== null && this.subtree.hasAnimatedImages();
    }

    /**
    Puts a camera over the selected nodes, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        const node = this.getSelectedNode();
        if (node === null) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        const right = node.getRightBounds();
        const left = node.getLeftBounds();
        const margin = DoomMapNodeViewer.NODE_MARGIN;
        DoomViewerPlanView.frame(
            camera,
            new Vector3Dd(
                Math.min(right.getMinimum().x(), left.getMinimum().x()) - margin,
                Math.min(right.getMinimum().y(), left.getMinimum().y()) - margin,
                minimum.z(),
            ),
            new Vector3Dd(
                Math.max(right.getMaximum().x(), left.getMaximum().x()) + margin,
                Math.max(right.getMaximum().y(), left.getMaximum().y()) + margin,
                maximum.z(),
            ),
        );
    }

    /**
    Draws the map with the subtree of the drawn node: first the subtree with its surfaces, so that the rest of the map,
    drawn as the configuration says, is hidden behind it and not over it
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public async drawMap(
        gl: WebGL2RenderingContext,
        camera: Camera,
        quality: RendererConfiguration,
        tic: number,
    ): Promise<void> {
        this.releaseStale(gl);
        if (this.subtree === null || this.rest === null) {
            return;
        }
        await this.subtree.draw(gl, camera, DoomMapNodeViewer.surfacesOf(quality), tic);
        await this.rest.draw(gl, camera, quality, tic);
    }

    /** Draws the figure of the drawn node over what was drawn before, or nothing */
    public async draw(gl: WebGL2RenderingContext, camera: Camera): Promise<void> {
        const tree = this.tree;
        const index = this.getDrawnIndex();
        if (tree === null || index < 0) {
            return;
        }
        await this.renderer.draw(
            gl,
            camera,
            index,
            index === tree.getRoot(),
            tree.getNode(index),
            this.partition,
            this.height,
            this.layout!.getChildColor(index, 0),
            this.layout!.getChildColor(index, 1),
        );
    }

    /** The configuration of the subtree: the one of the viewer, with its surfaces and nothing else */
    private static surfacesOf(quality: RendererConfiguration): RendererConfiguration {
        const surfaces = quality.clone();
        surfaces.setSurfaces(true);
        surfaces.setWires(false);
        surfaces.setPoints(false);
        surfaces.setBoundingVolume(false);
        surfaces.setNormals(false);
        surfaces.setTrianglesNormals(false);
        surfaces.setSelectionCorners(false);
        return surfaces;
    }

    private releaseStale(gl: WebGL2RenderingContext): void {
        for (const renderer of this.stale) {
            renderer.release(gl);
        }
        this.stale = [];
    }

    /** Releases the GPU objects. PRE: the context that drew the nodes is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        this.unselectAll();
        this.releaseStale(gl);
        this.renderer.release(gl);
    }
}
