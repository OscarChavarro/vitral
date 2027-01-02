import {
    BinarySpacePartitionTreeSource,
    BinaryTreeLayout,
    type Camera,
    type ColorRgb,
    type Ray,
    type Vector3Dd,
} from "@vitral/base";
import { DividedSpace } from "./DividedSpace";
import type { PropertyField } from "./ElementFields";
import type { InteriorSession } from "./InteriorSession";
import type { CellKind, DerivedFile, InteriorElement } from "./InteriorTypes";
import { Planar } from "./Planar";
import { WebGLCellRenderer } from "./WebGLCellRenderer";

/** A node or a leaf of the tree, by its number */
export interface TreeElement {
    readonly isLeaf: boolean;
    readonly index: number;
}

/**
The space of the environment that is open, divided in convex cells for the sound: how it is asked, and what is shown of
it. One element of the tree is selected, the same one over the building and in the drawing of the tree.
*/
export class CellView {
    private static readonly FILE = "bsp.json";
    private static readonly KINDS: readonly (readonly [CellKind, string])[] = [
        ["air", "Air"],
        ["furniture", "Furniture"],
        ["wall", "Walls"],
        ["outside", "Outside"],
    ];
    private static readonly ALL = "all";
    private static readonly NONE = "";

    private readonly renderer = new WebGLCellRenderer();
    private space: DividedSpace | null = null;
    private layout: BinaryTreeLayout | null = null;
    /** The name and the hash of the last file that was asked */
    private readKey: string | null = null;
    private isReading = false;
    private isDividing = false;
    private selected: TreeElement | null = null;
    private hovered: { readonly leaf: number | null; readonly place: Vector3Dd; readonly floor: Vector3Dd } | null =
        null;
    /** The source whose cell was asked */
    private chosenPlace: string | null = null;
    private isApart = false;
    private shownKind: CellKind | typeof CellView.ALL = "air";
    private gap = 0.2;
    private height = 1.2;
    private settings = { walls: false, furniture: true };

    /**
    @param changed called when there is something else to show
    @param report tells something to the user
    @param chosen called when the user chooses an element, before `changed`
    */
    public constructor(
        private readonly session: InteriorSession,
        private readonly changed: () => void,
        private readonly report: (message: string, isError: boolean) => void,
        private readonly chosen: () => void,
    ) {}

    /** The cells that are saved, which can be of the building before its last changes */
    public getFile(): DerivedFile | null {
        return this.session.getFile(CellView.FILE);
    }

    /** @returns null until it was read */
    public getSpace(): DividedSpace | null {
        return this.space;
    }

    /** The drawing of the tree, or null when there is no space */
    public getLayout(): BinaryTreeLayout | null {
        return this.layout;
    }

    public isBusy(): boolean {
        return this.isDividing;
    }

    public isStale(): boolean {
        return this.getFile()?.isStale === true;
    }

    /** Whether the cells are drawn in place of the building */
    public hidesBuilding(): boolean {
        return this.isApart && this.space !== null;
    }

    public getSelected(): TreeElement | null {
        return this.selected;
    }

    public select(element: TreeElement | null): void {
        this.selected = element;
        if (element !== null) {
            this.isApart = false;
        }
        this.chosen();
        this.changed();
    }

    public getFields(): readonly PropertyField[] {
        const places = this.listPlaces();
        const leaf = this.selected?.isLeaf === true ? this.selected.index : null;
        // Several can be in one cell
        const inCell = places.filter((place) => leaf !== null && this.leafOf(place) === leaf);
        const found = inCell.find(({ id }) => id === this.chosenPlace) ?? inCell[0];
        return [
            {
                id: "cells",
                label: "Show",
                kind: "choice",
                value: this.isApart ? CellView.ALL : "one",
                options: [
                    ["one", "One cell, or one plane"],
                    [CellView.ALL, "All the cells, apart"],
                ],
            },
            this.isApart
                ? {
                      id: "kind",
                      label: "Cells of",
                      kind: "choice",
                      value: this.shownKind,
                      options: [...CellView.KINDS, [CellView.ALL, "Everything"]],
                  }
                : {
                      id: "place",
                      label: "Cell of",
                      kind: "choice",
                      value: found?.id ?? CellView.NONE,
                      options: [
                          [CellView.NONE, places.length === 0 ? "No sources yet" : "Choose a source"],
                          ...places.map(({ id, name }) => [id, name] as const),
                      ],
                  },
            this.isApart
                ? { id: "gap", label: "Apart", kind: "number", value: this.gap, smallest: 0, largest: 1, step: 0.05 }
                : {
                      id: "height",
                      label: "Height",
                      kind: "number",
                      value: this.height,
                      smallest: 0,
                      largest: 20,
                      step: 0.1,
                  },
            { id: "walls", label: "With walls", kind: "flag", value: this.settings.walls },
            { id: "furniture", label: "With furniture", kind: "flag", value: this.settings.furniture },
        ];
    }

    public setField(id: string, value: unknown): void {
        if (id === "cells") {
            this.isApart = value === CellView.ALL;
        } else if (id === "kind") {
            this.shownKind = value as CellKind | typeof CellView.ALL;
        } else if (id === "gap") {
            this.gap = Number(value);
        } else if (id === "height") {
            this.height = Number(value);
        } else if (id === "walls" || id === "furniture") {
            this.settings = { ...this.settings, [id]: value === true };
        } else if (id === "place") {
            const place = this.listPlaces().find((each) => each.id === value);
            this.chosenPlace = place?.id ?? null;
            const leaf = place === undefined ? null : this.leafOf(place);
            this.select(leaf === null ? null : { isLeaf: true, index: leaf });
        }
    }

    public getHint(): string {
        if (this.isDividing) {
            return "Dividing the space";
        }
        if (this.isReading) {
            return "Reading the cells";
        }
        if (this.space === null) {
            return "Divide the space to see its cells";
        }
        if (this.isStale()) {
            return "The cells are of the building before its last changes: divide the space again";
        }
        if (this.isApart) {
            return "Click the tree to see only one cell";
        }
        return this.selected === null ? "Click the floor, or the tree, to see a cell" : this.describe(this.selected);
    }

    /** What an element of the tree is, in some words */
    public describe({ isLeaf, index }: TreeElement): string {
        const space = this.space!;
        if (!isLeaf) {
            return `Node ${index}: the plane ${this.describePlane(index)}`;
        }
        const names = new Map(this.listElements().map(({ id, name }) => [id, name]));
        const around = space.listElements(index).map((id) => names.get(id) ?? id);
        const kind = CellView.KINDS.find(([each]) => each === space.getKind(index))![1].toLowerCase();
        const end = around.length === 0 ? "without surfaces" : "with surfaces of " + around.join(", ");
        return `Cell ${index}: ${kind}, ${space.getVolume(index).toFixed(2)} m³, ${end}`;
    }

    /** How many things the space has */
    public getSummary(): string {
        if (this.space === null) {
            return "";
        }
        const { polygons, nodes, leaves, depth, cells } = this.space.getCounts();
        const kinds = CellView.KINDS.filter(([kind]) => cells[kind] !== undefined).map(
            ([kind, name]) => `${name.toLowerCase()} ${cells[kind]}`,
        );
        return `${polygons} polygons, ${nodes} nodes, ${depth} levels, ${leaves} cells: ${kinds.join(", ")}`;
    }

    /** Divides the space of the environment as it is now */
    public async divide(): Promise<boolean> {
        this.isDividing = true;
        this.changed();
        const answer = await this.session.divideSpace(this.settings);
        this.isDividing = false;
        if (answer !== null) {
            const { polygons, leaves } = answer.content;
            this.report(`${polygons} polygons gave ${leaves} cells in ${answer.milliseconds} ms`, false);
        }
        this.changed();
        return answer !== null;
    }

    /** Reads the cells when they are other than the ones that are shown. It does not wait */
    public update(isShown: boolean): void {
        const name = this.session.getState()?.name;
        const file = this.getFile();
        if (this.readKey !== null && (file === null || !this.readKey.startsWith(name + "/"))) {
            this.setSpace(null);
            this.readKey = null;
            this.isReading = false;
        }
        const key = name + "/" + file?.hash;
        if (isShown && file !== null && key !== this.readKey) {
            this.readKey = key;
            void this.load(key);
        }
    }

    // The pointer, over the floor

    public hover(ray: Ray): void {
        const floor = Planar.crossPlane(ray, 0.0);
        if (floor === null || this.space === null || this.isApart) {
            this.hovered = null;
            return;
        }
        const place = Planar.lifted(floor, this.height);
        this.hovered = { leaf: this.space.findLeaf(place), place, floor: Planar.lifted(floor, 0.0) };
    }

    public leave(): void {
        this.hovered = null;
    }

    public click(ray: Ray): void {
        this.hover(ray);
        const leaf = this.hovered?.leaf ?? null;
        this.select(leaf === null ? null : { isLeaf: true, index: leaf });
    }

    // Drawing

    /** Draws all the cells apart, in place of the building */
    public async drawCells(gl: WebGL2RenderingContext, camera: Camera): Promise<void> {
        if (this.space !== null) {
            const kind = this.shownKind === CellView.ALL ? null : this.shownKind;
            await this.renderer.drawApart(gl, camera, this.space, kind, this.gap);
        }
    }

    /** Draws what is selected and what is under the pointer, over the building */
    public async drawMarks(gl: WebGL2RenderingContext, camera: Camera, pixelRatio: number): Promise<void> {
        const { space, selected, hovered, layout } = this;
        if (space === null || layout === null || this.isApart) {
            return;
        }
        if (selected?.isLeaf === true) {
            await this.renderer.drawCell(gl, camera, space, selected.index, pixelRatio);
        } else if (selected !== null) {
            const colors = [0, 1].map((side) => layout.getChildColor(selected.index, side)) as [
                ColorRgb | null,
                ColorRgb | null,
            ];
            await this.renderer.drawNode(gl, camera, space, selected.index, colors, pixelRatio);
        }
        if (hovered !== null) {
            await this.renderer.drawPointer(gl, camera, space, hovered, pixelRatio);
        }
    }

    private async load(key: string): Promise<void> {
        this.isReading = true;
        this.changed();
        try {
            const bytes = await this.session.readFile(CellView.FILE);
            if (key === this.readKey && bytes !== null) {
                this.setSpace(DividedSpace.read(bytes));
            }
        } catch (error) {
            if (key === this.readKey) {
                this.setSpace(null);
                const reason = error instanceof Error ? error.message : String(error);
                this.report("The cells were not read. " + reason, true);
            }
        }
        if (key === this.readKey) {
            this.isReading = false;
            this.changed();
        }
    }

    private setSpace(space: DividedSpace | null): void {
        this.space = space;
        this.layout = space === null ? null : new BinaryTreeLayout(new BinarySpacePartitionTreeSource(space.getTree()));
        this.selected = null;
        this.hovered = null;
        if (space !== null) {
            this.settings = { ...space.getSettings() };
        }
    }

    /** As `z = 0.8`, or `0.5 x + 0.866 y = 3` when it is oblique */
    private describePlane(node: number): string {
        const { normal, points } = this.space!.getSection(node);
        const written = (value: number): string => String(Number(value.toFixed(3)));
        const terms = (["x", "y", "z"] as const)
            .map((axis) => ({ axis, factor: written(normal[axis]()) }))
            .filter(({ factor }) => Number(factor) !== 0)
            .map(({ axis, factor }) => (factor === "1" ? axis : `${factor} ${axis}`));
        return `${terms.join(" + ")} = ${written(points[0].dotProduct(normal))}`;
    }

    private listElements(): readonly InteriorElement[] {
        return this.session.getState()?.environment.elements ?? [];
    }

    /** What has a place for the sound */
    private listPlaces(): readonly Extract<InteriorElement, { type: "source" | "microphone" }>[] {
        return this.listElements().filter(
            (element): element is Extract<InteriorElement, { type: "source" | "microphone" }> =>
                element.type === "source" || element.type === "microphone",
        );
    }

    private leafOf({ position }: Extract<InteriorElement, { type: "source" | "microphone" }>): number | null {
        return this.space?.findLeaf(Planar.lifted(position, position.z)) ?? null;
    }
}
