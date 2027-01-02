import type { InteriorElement } from "../InteriorTypes";
import { BuildTool, type ToolFeedback, type ToolPointer } from "./BuildTool";

/** Removes what is clicked, with what can not be without it */
export class RemoveTool extends BuildTool {
    private target: InteriorElement | null = null;

    public override move(pointer: ToolPointer): void {
        this.target = this.findTarget(pointer);
    }

    public override click(pointer: ToolPointer): void {
        this.move(pointer);
        if (this.target !== null) {
            void this.commit({ command: "element_remove", element: this.target.id });
            this.target = null;
        }
    }

    public override getFeedback(): ToolFeedback {
        return this.target === null
            ? BuildTool.NO_FEEDBACK
            : { ...BuildTool.NO_FEEDBACK, highlights: [{ element: this.target.id, surface: null, kind: "invalid" }] };
    }

    public override getHint(): string {
        const element = this.target;
        return element === null
            ? "Click what you want to remove. Ctrl+Z brings it back."
            : `Click to remove ${element.name}` + (element.type === "room" ? " with its openings." : ".");
    }
}
