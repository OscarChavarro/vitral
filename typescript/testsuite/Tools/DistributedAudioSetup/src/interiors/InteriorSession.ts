import { InteriorClient, InteriorProblem } from "./InteriorClient";
import { FurnitureCatalog } from "./FurnitureCatalog";
import type {
    CheckAnswer,
    CommandResult,
    DerivedFile,
    DivisionAnswer,
    DivisionSettings,
    ExportAnswer,
    InteriorCommand,
    InteriorMesh,
    InteriorState,
    RadiosityDevice,
    RadiosityJob,
    RadiosityQuality,
    SourceSound,
} from "./InteriorTypes";

/** Who is told of what happens with the environment that is open */
export interface InteriorSessionListener {
    /** The connection, the list of environments, or the one that is open changed */
    sessionChanged(): void;
    /** There is other mesh, or none */
    meshChanged(): void;
    /** A calculation of light of the environment that is open advanced, or ended */
    jobChanged(job: RadiosityJob): void;
    reportNotice(message: string, isError: boolean): void;
}

/** What opens the events of the backend; the one of the browser is `EventSource` */
export type EventSourceFactory = (address: string) => EventSource;

/**
The environment that the page shows, always as the backend has it: each change, of this page or of other program,
is read again.

The commands are executed in the order in which they are given, each one over the result of the one before.
*/
export class InteriorSession {
    private events: EventSource | null = null;
    private isConnected = false;
    private catalog = new FurnitureCatalog();
    private names: readonly string[] = [];
    private state: InteriorState | null = null;
    private mesh: InteriorMesh | null = null;
    private files: readonly DerivedFile[] = [];
    private sounds: readonly SourceSound[] = [];
    private job: RadiosityJob | null = null;
    private work: Promise<unknown> = Promise.resolve();
    private isReadingMesh = false;
    private isMeshOld = false;

    public constructor(
        private readonly listener: InteriorSessionListener,
        private readonly client: InteriorClient = new InteriorClient(),
        private readonly openEvents: EventSourceFactory = (address) => new EventSource(address),
    ) {}

    /** Begins to listen to the backend; when it is lost, the browser tries again until it comes back */
    public connect(): void {
        if (this.events !== null) {
            return;
        }
        const events = this.openEvents(InteriorClient.ROOT + "/events");
        this.events = events;
        events.addEventListener("connected", () => void this.onConnected());
        events.addEventListener("error", () => this.setConnected(false));
        events.addEventListener("created", () => void this.readNames());
        events.addEventListener("environment", (event) => {
            const change = JSON.parse((event as MessageEvent<string>).data) as { name: string; result: CommandResult };
            if (change.name === this.state?.name && change.result.revision > this.state.revision) {
                void this.refresh();
            }
        });
        events.addEventListener("mesh", (event) => {
            const ready = JSON.parse((event as MessageEvent<string>).data) as { name: string; revision: number };
            if (ready.name === this.state?.name && ready.revision > (this.mesh?.revision ?? -1)) {
                this.readMesh();
            }
        });
        events.addEventListener("file", (event) => {
            const change = JSON.parse((event as MessageEvent<string>).data) as { name: string; file: DerivedFile };
            if (change.name === this.state?.name) {
                this.setFile(change.file);
            }
        });
        events.addEventListener("job", (event) => {
            this.setJob(JSON.parse((event as MessageEvent<string>).data) as RadiosityJob);
        });
        events.addEventListener("meshFailure", (event) => {
            const failure = JSON.parse((event as MessageEvent<string>).data) as {
                name: string;
                message: string;
                isUndone: boolean;
            };
            if (failure.name === this.state?.name) {
                const end = failure.isUndone ? " The last command was undone." : "";
                this.listener.reportNotice(failure.message + "." + end, true);
            }
        });
    }

    public close(): void {
        this.events?.close();
        this.events = null;
    }

    public isReady(): boolean {
        return this.isConnected;
    }

    public getNames(): readonly string[] {
        return this.names;
    }

    /** It is empty until the backend answers */
    public getCatalog(): FurnitureCatalog {
        return this.catalog;
    }

    public getState(): InteriorState | null {
        return this.state;
    }

    /** The last mesh that arrived: it can be of a revision before the one of the state */
    public getMesh(): InteriorMesh | null {
        return this.mesh;
    }

    /** @returns null when it was not made yet */
    public getFile(name: string): DerivedFile | null {
        return this.files.find(({ file }) => file === name) ?? null;
    }

    /** @returns what is known of the file of a source, or null */
    public getSound(source: string): SourceSound | null {
        return this.sounds.find(({ element }) => element === source) ?? null;
    }

    /** Tells the listener to look again at what it shows */
    public notifyChange(): void {
        this.listener.sessionChanged();
    }

    public async readFile(name: string): Promise<Uint8Array | null> {
        return this.state === null ? null : this.client.readFile(this.state.name, name);
    }

    /** The last calculation of light of the environment that is known, or null */
    public getJob(): RadiosityJob | null {
        return this.job;
    }

    /** @returns the calculation, which begins later, or null when it was refused, which the listener already knows */
    public computeRadiosity(quality: RadiosityQuality, device: RadiosityDevice): Promise<RadiosityJob | null> {
        return this.enqueue(async () => {
            try {
                if (this.state === null) {
                    return null;
                }
                const job = await this.client.computeRadiosity(this.state.name, quality, device);
                // Its events can arrive before the answer, and say more
                if (this.job?.id !== job.id) {
                    this.setJob(job);
                }
                return job;
            } catch (error) {
                this.report(error);
                return null;
            }
        });
    }

    public async cancelJob(): Promise<void> {
        try {
            if (this.job !== null) {
                this.setJob(await this.client.cancelJob(this.job.id));
            }
        } catch (error) {
            this.report(error);
        }
    }

    public async open(name: string): Promise<boolean> {
        return this.show(() => this.client.getState(name));
    }

    public async create(name: string): Promise<boolean> {
        return this.show(() => this.client.create(name));
    }

    /** @returns what changed, or null when the command was refused, which the listener already knows */
    public execute(command: InteriorCommand): Promise<CommandResult | null> {
        return this.edit((state) => this.client.execute(state.name, state.revision, command));
    }

    public undo(): Promise<CommandResult | null> {
        return this.edit((state) => this.client.repeat(state.name, state.revision, "undo"));
    }

    public redo(): Promise<CommandResult | null> {
        return this.edit((state) => this.client.repeat(state.name, state.revision, "redo"));
    }

    /** @returns the model that was made, or null when there is none, which the listener already knows */
    public exportMgf(): Promise<ExportAnswer | null> {
        return this.enqueue(async () => {
            try {
                return this.state === null ? null : await this.client.exportMgf(this.state.name);
            } catch (error) {
                this.report(error);
                return null;
            }
        });
    }

    /** @returns what the space has, or null when it was not divided, which the listener already knows */
    public divideSpace(settings: DivisionSettings): Promise<DivisionAnswer | null> {
        return this.enqueue(async () => {
            try {
                if (this.state === null) {
                    return null;
                }
                const answer = await this.client.divideSpace(this.state.name, settings);
                this.setFile(answer.file);
                return answer;
            } catch (error) {
                this.report(error);
                return null;
            }
        });
    }

    /** Waits until all the commands that were given have their answer */
    public async settle(): Promise<void> {
        await this.work;
    }

    /** @throws InteriorProblem when the command would be refused */
    public check(command: InteriorCommand): Promise<CheckAnswer> {
        const state = this.state;
        return state === null
            ? Promise.reject(new InteriorProblem("noEnvironment", "Open an environment first"))
            : this.client.check(state.name, state.revision, command);
    }

    private async onConnected(): Promise<void> {
        this.setConnected(true);
        await Promise.all([this.readCatalog(), this.readNames()]);
        if (this.state !== null) {
            await this.refresh();
        }
    }

    private setConnected(newState: boolean): void {
        if (this.isConnected !== newState) {
            this.isConnected = newState;
            this.listener.sessionChanged();
        }
    }

    private async readCatalog(): Promise<void> {
        try {
            this.catalog = new FurnitureCatalog(await this.client.listFurniture());
            this.listener.sessionChanged();
        } catch (error) {
            this.report(error);
        }
    }

    private async readNames(): Promise<void> {
        try {
            this.names = await this.client.list();
            this.listener.sessionChanged();
        } catch (error) {
            this.report(error);
        }
    }

    private async show(read: () => Promise<InteriorState>): Promise<boolean> {
        return this.enqueue(async () => {
            try {
                this.state = await read();
            } catch (error) {
                this.report(error);
                return false;
            }
            this.mesh = null;
            this.job = null;
            await this.readDerived();
            this.listener.sessionChanged();
            this.listener.meshChanged();
            this.readMesh();
            return true;
        });
    }

    private edit(send: (state: InteriorState) => Promise<CommandResult>): Promise<CommandResult | null> {
        return this.enqueue(async () => {
            if (this.state === null) {
                return null;
            }
            try {
                const result = await send(this.state);
                await this.readState();
                this.readMesh();
                result.notices.forEach((notice) => this.listener.reportNotice(notice, false));
                return result;
            } catch (error) {
                if (error instanceof InteriorProblem && error.problem === "staleRevision") {
                    await this.readState().catch(() => undefined);
                    this.readMesh();
                    this.listener.reportNotice("Another program changed the environment: look at it again", true);
                } else {
                    this.report(error);
                }
                return null;
            }
        });
    }

    private refresh(): Promise<void> {
        return this.enqueue(async () => {
            try {
                await this.readState();
                this.readMesh();
            } catch (error) {
                this.report(error);
            }
        });
    }

    private async readState(): Promise<void> {
        if (this.state !== null) {
            this.state = await this.client.getState(this.state.name);
            await this.readDerived();
            this.listener.sessionChanged();
        }
    }

    /** What was made from the environment, and what is being made */
    private async readDerived(): Promise<void> {
        const { name } = this.state!;
        try {
            const [files, jobs, sounds] = await Promise.all([
                this.client.listFiles(name),
                this.client.listJobs(),
                this.client.listSounds(name),
            ]);
            this.files = files;
            this.sounds = sounds;
            this.job = jobs.filter((job) => job.name === name).at(-1) ?? null;
        } catch (error) {
            this.files = [];
            this.sounds = [];
            this.report(error);
        }
    }

    private setFile(made: DerivedFile): void {
        this.files = [...this.files.filter(({ file }) => file !== made.file), made];
        this.listener.sessionChanged();
    }

    private setJob(job: RadiosityJob): void {
        if (job.name === this.state?.name) {
            // One that waited is canceled when other takes its place, and the other is the one that counts
            if (job.state !== "canceled" || this.job === null || this.job.id === job.id) {
                this.job = job;
            }
            this.listener.jobChanged(job);
        }
    }

    /** Reads the mesh without stopping the commands. What changes meanwhile is read at the end, once */
    private readMesh(): void {
        if (this.isReadingMesh) {
            this.isMeshOld = true;
            return;
        }
        this.isReadingMesh = true;
        void (async () => {
            do {
                this.isMeshOld = false;
                const name = this.state!.name;
                try {
                    const mesh = await this.client.getMesh(name);
                    if (name === this.state!.name) {
                        this.mesh = mesh;
                        this.listener.meshChanged();
                    }
                } catch (error) {
                    // Of the other failure the events say more
                    if (!(error instanceof InteriorProblem && error.problem === "meshFailure")) {
                        this.report(error);
                    }
                }
            } while (this.isMeshOld);
            this.isReadingMesh = false;
        })();
    }

    private enqueue<T>(task: () => Promise<T>): Promise<T> {
        const result = this.work.then(task);
        this.work = result.catch(() => undefined);
        return result;
    }

    private report(error: unknown): void {
        if (error instanceof InteriorProblem && error.isUnreachable()) {
            this.setConnected(false);
        } else {
            this.listener.reportNotice(error instanceof Error ? error.message : String(error), true);
        }
    }
}
