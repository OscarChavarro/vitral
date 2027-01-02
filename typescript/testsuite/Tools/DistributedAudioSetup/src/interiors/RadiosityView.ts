import type { BuildingScene } from "./BuildingScene";
import type { PropertyField } from "./ElementFields";
import type { InteriorSession } from "./InteriorSession";
import type { DerivedFile, RadiosityDevice, RadiosityJob, RadiosityQuality } from "./InteriorTypes";
import { RadiosityMesh, type RadiosityArrays } from "./RadiosityMesh";

/** What the worker answers: one of them is null */
export interface RadiosityMessage {
    readonly arrays: RadiosityArrays | null;
    readonly failure: string | null;
}

/** What reads the file of a solution, out of the way of the page */
export type RadiosityReader = (bytes: Uint8Array) => Promise<RadiosityArrays>;

/** The light of the environment that is open: how it is asked, how its calculation goes, and its mesh */
export class RadiosityView {
    private static readonly FILE = "radiosity.wrl";

    private quality: RadiosityQuality = "draft";
    private device: RadiosityDevice = "gpu";
    /** The calculation that this page asked and has not ended */
    private askedId: string | null = null;
    private scene: BuildingScene | null = null;
    private mesh: RadiosityMesh | null = null;
    /** The name and the hash of the last file that was asked; the one of `mesh` when nothing is being read */
    private readKey: string | null = null;
    private isReading = false;
    /** The mesh was made with a building that may not be the one that was computed */
    private isSceneUnsure = false;

    /**
    @param changed called when there is something else to show
    @param report tells a failure to the user
    */
    public constructor(
        private readonly session: InteriorSession,
        private readonly changed: () => void,
        private readonly report: (message: string) => void,
        private readonly read: RadiosityReader = RadiosityView.readInWorker,
    ) {}

    /** The solution that is saved, which can be of the building before its last changes */
    public getFile(): DerivedFile | null {
        return this.session.getFile(RadiosityView.FILE);
    }

    public getMesh(): RadiosityMesh | null {
        return this.mesh;
    }

    public isComputing(): boolean {
        const state = this.session.getJob()?.state;
        return state === "queued" || state === "running";
    }

    public getFields(): readonly PropertyField[] {
        return [
            {
                id: "quality",
                label: "Quality",
                kind: "choice",
                value: this.quality,
                options: [
                    ["draft", "Draft: some seconds"],
                    ["final", "Final: finer, and slower"],
                ],
            },
            {
                id: "device",
                label: "Device",
                kind: "choice",
                value: this.device,
                options: [
                    ["gpu", "GPU"],
                    ["cpu", "CPU"],
                ],
            },
        ];
    }

    public setField(id: string, value: unknown): void {
        if (id === "quality") {
            this.quality = value as RadiosityQuality;
        } else if (id === "device") {
            this.device = value as RadiosityDevice;
        }
    }

    /** @param isShown whether the view of the radiosity is in use */
    public getHint(isShown: boolean): string {
        const job = this.session.getJob();
        if (job !== null && this.isComputing()) {
            return job.state === "queued"
                ? "The radiosity waits for another calculation to end"
                : `Computing the radiosity: step ${Math.max(job.iteration, 1)} of ${job.iterations}`;
        }
        if (this.isReading) {
            return "Reading the radiosity";
        }
        if (this.isStale()) {
            return "The radiosity is of the building before its last changes: compute it again";
        }
        return isShown ? "The radiosity is of the building as it is now" : "";
    }

    public isStale(): boolean {
        return this.getFile()?.isStale === true;
    }

    /** @returns whether the calculation began, or waits */
    public async compute(): Promise<boolean> {
        const job = await this.session.computeRadiosity(this.quality, this.device);
        this.askedId = job?.id ?? null;
        return job !== null;
    }

    public cancel(): void {
        void this.session.cancelJob();
    }

    /** @returns whether it is the one that this page asked, and it has a solution */
    public endJob(job: RadiosityJob): boolean {
        if (job.state === "failed") {
            const end = job.device === "gpu" && /gpu|vulkan/i.test(job.message ?? "") ? ". The CPU can compute it" : "";
            this.report("The radiosity was not computed. " + (job.message ?? "") + end);
        }
        const isAsked = job.id === this.askedId;
        if (isAsked && job.state !== "queued" && job.state !== "running") {
            this.askedId = null;
        }
        return isAsked && job.state === "done";
    }

    /** @param scene null when no building is shown */
    public setScene(scene: BuildingScene | null): void {
        this.scene = scene;
        if (this.mesh !== null && scene !== null && this.isSceneUnsure && !this.isStale()) {
            this.setMesh(this.mesh, scene);
        }
    }

    /** Reads the solution when it is other than the one that is shown. It does not wait */
    public update(isShown: boolean): void {
        const name = this.session.getState()?.name;
        const file = this.getFile();
        if (this.mesh !== null && (file === null || !this.readKey!.startsWith(name + "/"))) {
            this.forget();
        }
        const key = name + "/" + file?.hash;
        if (isShown && file !== null && this.scene !== null && key !== this.readKey) {
            this.readKey = key;
            void this.load(key);
        }
    }

    private async load(key: string): Promise<void> {
        this.isReading = true;
        this.changed();
        try {
            const bytes = await this.session.readFile(RadiosityView.FILE);
            const arrays = bytes === null ? null : await this.read(bytes);
            if (key === this.readKey && arrays !== null && this.scene !== null) {
                this.setMesh(arrays, this.scene);
            }
        } catch (error) {
            if (key === this.readKey) {
                this.report("The radiosity was not read. " + (error instanceof Error ? error.message : String(error)));
            }
        }
        if (key === this.readKey) {
            this.isReading = false;
            this.changed();
        }
    }

    private setMesh(arrays: RadiosityArrays, scene: BuildingScene): void {
        this.mesh = new RadiosityMesh(arrays, scene);
        this.isSceneUnsure = this.isStale();
    }

    private forget(): void {
        this.mesh = null;
        this.readKey = null;
        this.isReading = false;
    }

    private static readInWorker(this: void, bytes: Uint8Array): Promise<RadiosityArrays> {
        const worker = new Worker(new URL("./radiosity.worker", import.meta.url), { type: "module" });
        return new Promise<RadiosityArrays>((resolve, reject) => {
            worker.onmessage = ({ data }: MessageEvent<RadiosityMessage>): void =>
                data.arrays !== null ? resolve(data.arrays) : reject(new Error(data.failure ?? ""));
            worker.onerror = (event): void => reject(new Error(event.message));
            worker.postMessage(bytes, [bytes.buffer]);
        }).finally(() => worker.terminate());
    }
}
