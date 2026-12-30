import {
    Component,
    DestroyRef,
    ElementRef,
    Injector,
    afterNextRender,
    computed,
    inject,
    signal,
    viewChild,
} from "@angular/core";
import { SoundDrag } from "../../sounds/SoundDrag";
import type { SoundEntry } from "../../sounds/SoundEntry";
import { SetupState } from "../setup-state";

/** What is known of the content of a folder */
type FolderContent = readonly SoundEntry[] | "loading" | "failed";

interface TreeRow {
    readonly entry: SoundEntry;
    readonly depth: number;
    readonly isExpanded: boolean;
    /** What is written under an expanded folder that shows no entries */
    readonly message: string | null;
}

/**
The folders of the sounds, as a tree: a folder is read when it is opened. A click in a sound shows it in the player,
and so does moving to it with the arrows; a sound can be dragged to a loudspeaker of the room.
*/
@Component({
    selector: "app-sound-tree",
    templateUrl: "./sound-tree.html",
    styleUrl: "./sound-tree.sass",
})
export class SoundTree {
    /** Milliseconds in a row, with the keyboard, before its sound is loaded */
    private static readonly OPEN_DELAY = 200;
    private static readonly PAGE_ROWS = 15;
    /** The folder that the server gives; what is over it in the disk is not shown */
    private static readonly ROOT: SoundEntry = { name: "/", path: "", isFolder: true, size: 0 };

    private readonly state = inject(SetupState);
    private readonly injector = inject(Injector);
    private readonly tree = viewChild.required<ElementRef<HTMLDivElement>>("tree");
    private readonly contents = signal<ReadonlyMap<string, FolderContent>>(new Map());
    private readonly expanded = signal<ReadonlySet<string>>(new Set([SoundTree.ROOT.path]));
    private openTimer: ReturnType<typeof setTimeout> | undefined;

    protected readonly cursor = signal<string | null>(null);
    protected readonly selectedPath = computed(() => this.state.soundRequest()?.sound.path ?? null);
    protected readonly rows = computed(() => {
        const rows: TreeRow[] = [];
        this.addRow(SoundTree.ROOT, 0, rows);
        return rows;
    });

    constructor() {
        inject(DestroyRef).onDestroy(() => clearTimeout(this.openTimer));
        void this.loadFolder(SoundTree.ROOT.path);
    }

    protected onRowClick(row: TreeRow): void {
        this.tree().nativeElement.focus({ preventScroll: true });
        this.cursor.set(row.entry.path);
        clearTimeout(this.openTimer);
        this.open(row);
    }

    protected onDragStart(event: DragEvent, row: TreeRow): void {
        if (event.dataTransfer !== null && !row.entry.isFolder) {
            SoundDrag.write(event.dataTransfer, row.entry);
        }
    }

    protected onKeydown(event: KeyboardEvent): void {
        const rows = this.rows();
        if (event.altKey || event.ctrlKey || event.metaKey || rows.length === 0) {
            return;
        }
        const found = rows.findIndex((row) => row.entry.path === this.cursor());
        const index = Math.max(0, found);
        const row = rows[index];
        switch (event.key) {
            case "ArrowDown":
                this.moveTo(rows, found < 0 ? 0 : index + 1);
                break;
            case "ArrowUp":
                this.moveTo(rows, index - 1);
                break;
            case "PageDown":
                this.moveTo(rows, index + SoundTree.PAGE_ROWS);
                break;
            case "PageUp":
                this.moveTo(rows, index - SoundTree.PAGE_ROWS);
                break;
            case "Home":
                this.moveTo(rows, 0);
                break;
            case "End":
                this.moveTo(rows, rows.length - 1);
                break;
            case "ArrowRight":
                if (row.entry.isFolder && !row.isExpanded) {
                    this.open(row);
                }
                break;
            case "ArrowLeft":
                if (row.isExpanded) {
                    this.open(row);
                } else {
                    this.moveToParent(rows, index);
                }
                break;
            case " ":
            case "Enter":
                clearTimeout(this.openTimer);
                this.open(row);
                break;
            default:
                return;
        }
        event.preventDefault();
    }

    /** Shows a sound in the player, or opens or closes a folder; one that failed is read again */
    private open(row: TreeRow): void {
        const { entry } = row;
        if (!entry.isFolder) {
            this.state.soundRequest.set({ sound: entry, deviceName: null });
            return;
        }
        this.expanded.update((expanded) => {
            const next = new Set(expanded);
            if (!next.delete(entry.path)) {
                next.add(entry.path);
            }
            return next;
        });
        const content = this.contents().get(entry.path);
        if (!row.isExpanded && (content === undefined || content === "failed")) {
            void this.loadFolder(entry.path);
        }
    }

    private moveTo(rows: readonly TreeRow[], index: number): void {
        const row = rows[Math.max(0, Math.min(rows.length - 1, index))];
        this.cursor.set(row.entry.path);
        clearTimeout(this.openTimer);
        if (!row.entry.isFolder) {
            this.openTimer = setTimeout(() => this.open(row), SoundTree.OPEN_DELAY);
        }
        afterNextRender(
            () => this.tree().nativeElement.querySelector(".cursor")?.scrollIntoView({ block: "nearest" }),
            { injector: this.injector },
        );
    }

    private moveToParent(rows: readonly TreeRow[], index: number): void {
        for (let i = index - 1; i >= 0; i--) {
            if (rows[i].depth < rows[index].depth) {
                this.moveTo(rows, i);
                return;
            }
        }
    }

    private async loadFolder(path: string): Promise<void> {
        this.setContent(path, "loading");
        try {
            const response = await fetch("/sounds/folder?" + new URLSearchParams({ path }).toString());
            this.setContent(path, response.ok ? ((await response.json()) as SoundEntry[]) : "failed");
        } catch {
            this.setContent(path, "failed");
        }
    }

    private setContent(path: string, content: FolderContent): void {
        this.contents.update((contents) => new Map(contents).set(path, content));
    }

    /** Adds an entry and, when it is an open folder, the ones that it has */
    private addRow(entry: SoundEntry, depth: number, rows: TreeRow[]): void {
        const isExpanded = entry.isFolder && this.expanded().has(entry.path);
        const content = this.contents().get(entry.path);
        rows.push({ entry, depth, isExpanded, message: isExpanded ? SoundTree.messageOf(content) : null });
        if (isExpanded && Array.isArray(content)) {
            for (const child of content as readonly SoundEntry[]) {
                this.addRow(child, depth + 1, rows);
            }
        }
    }

    private static messageOf(content: FolderContent | undefined): string | null {
        switch (content) {
            case undefined:
            case "loading":
                return "Reading…";
            case "failed":
                return "The folder could not be read";
            default:
                return content.length === 0 ? "No sounds" : null;
        }
    }
}
