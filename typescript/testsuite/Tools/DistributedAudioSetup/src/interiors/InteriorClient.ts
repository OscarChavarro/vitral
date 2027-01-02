import type {
    CatalogPiece,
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

/** A request that the backend refused, or that did not arrive to it */
export class InteriorProblem extends Error {
    /** @param problem name of the rule or of the problem; `unreachable` when there is no answer of the backend */
    public constructor(
        public readonly problem: string,
        message: string,
        public readonly elements: readonly string[] = [],
    ) {
        super(message);
    }

    public isUnreachable(): boolean {
        return this.problem === "unreachable";
    }
}

/** The requests of the backend of interiors, which the server of the page passes to it */
export class InteriorClient {
    public static readonly ROOT = "/interiors";

    public async list(): Promise<readonly string[]> {
        const answer = await this.request<{ environments: { name: string }[] }>("GET", "/environments");
        return answer.environments.map((entry) => entry.name);
    }

    public async listFurniture(): Promise<readonly CatalogPiece[]> {
        return (await this.request<{ furniture: CatalogPiece[] }>("GET", "/catalog")).furniture;
    }

    public create(name: string): Promise<InteriorState> {
        return this.request("POST", "/environments", { name });
    }

    public getState(name: string): Promise<InteriorState> {
        return this.request("GET", InteriorClient.pathOf(name));
    }

    public getMesh(name: string): Promise<InteriorMesh> {
        return this.request("GET", InteriorClient.pathOf(name) + "/meshes");
    }

    public async execute(name: string, revision: number, command: InteriorCommand): Promise<CommandResult> {
        return (await this.edit(name, { revision, command })).result;
    }

    public async repeat(name: string, revision: number, action: "undo" | "redo"): Promise<CommandResult> {
        return (await this.edit(name, { revision, action })).result;
    }

    public check(name: string, revision: number, command: InteriorCommand): Promise<CheckAnswer> {
        return this.request("POST", InteriorClient.pathOf(name) + "/checks", { revision, command });
    }

    /** Makes the model of the environment as it is now, which then is in `addressOf` */
    public exportMgf(name: string): Promise<ExportAnswer> {
        return this.request("POST", InteriorClient.pathOf(name) + "/mgf", {});
    }

    /** Divides the space of the environment as it is now in cells, which then are in `addressOf` */
    public divideSpace(name: string, settings: DivisionSettings): Promise<DivisionAnswer> {
        return this.request("POST", InteriorClient.pathOf(name) + "/bsp", settings);
    }

    /** The files of the sources that have one */
    public async listSounds(name: string): Promise<readonly SourceSound[]> {
        return (await this.request<{ sounds: SourceSound[] }>("GET", InteriorClient.pathOf(name) + "/sounds")).sounds;
    }

    /** The files that were made from the environment */
    public async listFiles(name: string): Promise<readonly DerivedFile[]> {
        return (await this.request<{ files: DerivedFile[] }>("GET", InteriorClient.pathOf(name) + "/files")).files;
    }

    public async readFile(name: string, file: string): Promise<Uint8Array> {
        try {
            const response = await fetch(InteriorClient.addressOf(name, file));
            if (response.ok) {
                return new Uint8Array(await response.arrayBuffer());
            }
        } catch {
            throw InteriorClient.unreachable();
        }
        throw new InteriorProblem("unknownFile", file + " of " + name + " is not there");
    }

    /** Asks for the light of the environment as it is now */
    public computeRadiosity(name: string, quality: RadiosityQuality, device: RadiosityDevice): Promise<RadiosityJob> {
        return this.request("POST", InteriorClient.pathOf(name) + "/radiosity", { quality, device });
    }

    /** The calculations of all the environments, the last one at the end */
    public async listJobs(): Promise<readonly RadiosityJob[]> {
        return (await this.request<{ jobs: RadiosityJob[] }>("GET", "/jobs")).jobs;
    }

    public cancelJob(id: string): Promise<RadiosityJob> {
        return this.request("DELETE", "/jobs/" + encodeURIComponent(id));
    }

    public static addressOf(name: string, file: string): string {
        return InteriorClient.ROOT + InteriorClient.pathOf(name) + "/files/" + encodeURIComponent(file);
    }

    private edit(name: string, body: object): Promise<{ result: CommandResult }> {
        return this.request("POST", InteriorClient.pathOf(name) + "/commands", body);
    }

    private static unreachable(): InteriorProblem {
        return new InteriorProblem("unreachable", "The backend of interiors does not answer");
    }

    private static pathOf(name: string): string {
        return "/environments/" + encodeURIComponent(name);
    }

    private async request<T>(method: string, path: string, body?: object): Promise<T> {
        let answer: { problem?: string; message?: string; elements?: string[] };
        let isRight: boolean;
        try {
            const response = await fetch(InteriorClient.ROOT + path, {
                method,
                headers: body === undefined ? {} : { "Content-Type": "application/json" },
                body: body === undefined ? undefined : JSON.stringify(body),
            });
            isRight = response.ok;
            // Without the backend, the server of the page answers with a text
            answer = (await response.json()) as typeof answer;
        } catch {
            throw InteriorClient.unreachable();
        }
        if (!isRight) {
            throw new InteriorProblem(
                answer.problem ?? "unknown",
                answer.message ?? "Unknown problem",
                answer.elements,
            );
        }
        return answer as T;
    }
}
