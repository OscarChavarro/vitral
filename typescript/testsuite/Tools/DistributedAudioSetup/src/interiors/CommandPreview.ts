import { InteriorProblem } from "./InteriorClient";
import { FeedbackShapes, type FeedbackShape } from "./EditorFeedback";
import type { CheckAnswer, InteriorCommand } from "./InteriorTypes";

/**
What a command would do, asked to the backend while the pointer moves. Only one question is on its way, and then the last
one is asked: the ones between them are never sent.

Until an answer arrives the shape of before stays, as the answers take a few milliseconds. A command that is refused is
drawn where the pointer wants it, and a valid one where the backend would put it, which may be beside a near wall.
*/
export class CommandPreview {
    private wanted: { readonly command: InteriorCommand; readonly local: readonly FeedbackShape[] } | null = null;
    private shapes: readonly FeedbackShape[] = [];
    private message: string | null = null;
    private isAsking = false;

    /** @param changed is called when an answer changes what is shown */
    public constructor(
        private readonly check: (command: InteriorCommand) => Promise<CheckAnswer>,
        private readonly changed: () => void,
    ) {}

    /** @param local what the gesture draws by itself */
    public show(command: InteriorCommand, local: readonly FeedbackShape[]): void {
        const isSame = this.wanted !== null && JSON.stringify(this.wanted.command) === JSON.stringify(command);
        this.wanted = { command, local };
        if (this.shapes.length === 0) {
            this.shapes = local;
        }
        if (!isSame && !this.isAsking) {
            void this.ask();
        }
    }

    public clear(): void {
        this.wanted = null;
        this.shapes = [];
        this.message = null;
    }

    public getShapes(): readonly FeedbackShape[] {
        return this.shapes;
    }

    /** Why the command would be refused, or what the user should know of it, or null */
    public getMessage(): string | null {
        return this.message;
    }

    private async ask(): Promise<void> {
        this.isAsking = true;
        while (this.wanted !== null) {
            const asked = this.wanted;
            let shapes: readonly FeedbackShape[];
            let message: string | null;
            try {
                const answer = await this.check(asked.command);
                shapes = answer.outlines.map((outline) => FeedbackShapes.ofOutline(outline, "valid"));
                // What has no volume, as a paint, is drawn by the gesture
                shapes = shapes.length > 0 ? shapes : asked.local.map((shape) => ({ ...shape, kind: "valid" }));
                message = answer.result.notices[0] ?? null;
            } catch (error) {
                const isRefused = error instanceof InteriorProblem && !error.isUnreachable();
                shapes = asked.local.map((shape) => ({ ...shape, kind: isRefused ? "invalid" : "pending" }));
                // An old revision is read again in a moment
                const isOld = error instanceof InteriorProblem && error.problem === "staleRevision";
                message = error instanceof Error && !isOld ? error.message : null;
            }
            // Meanwhile the gesture can have ended
            if (this.wanted === null) {
                break;
            }
            this.shapes = shapes;
            this.message = message;
            this.changed();
            if (JSON.stringify(this.wanted.command) === JSON.stringify(asked.command)) {
                break;
            }
        }
        this.isAsking = false;
    }
}
