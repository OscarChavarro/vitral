import type { LightElement, OpeningElement } from "../InteriorTypes";
import { LightColor } from "../LightColor";
import { BuildTool, type ToolFeedback, type ToolPointer } from "./BuildTool";

/** Makes the light of the day come in by the window that is clicked */
export class DaylightTool extends BuildTool {
    private window: OpeningElement | null = null;

    public override move(pointer: ToolPointer): void {
        const element = this.context
            .getScene()
            ?.getInterior()
            .elements.find((each) => each.id === pointer.picked?.element);
        this.window = element?.type === "opening" && element.kind === "window" ? element : null;
    }

    public override click(pointer: ToolPointer): void {
        this.move(pointer);
        if (this.window === null || this.findDaylight() !== null) {
            return;
        }
        const { values } = this.context;
        void this.commit({
            command: "light_add",
            kind: "daylight",
            window: this.window.id,
            color: LightColor.fromHex(values.daylightColor),
            emittance: values.daylightEmittance,
        });
    }

    public override getFeedback(): ToolFeedback {
        if (this.window === null) {
            return BuildTool.NO_FEEDBACK;
        }
        const kind = this.findDaylight() === null ? "valid" : "invalid";
        return { ...BuildTool.NO_FEEDBACK, highlights: [{ element: this.window.id, surface: null, kind }] };
    }

    public override getHint(): string {
        if (this.window === null) {
            return "Click a window, and the light of the day comes in by it.";
        }
        return this.findDaylight() === null
            ? `Click to give ${this.window.name} the light of the day.`
            : `${this.window.name} already has the light of the day. The hand selects it, to change it.`;
    }

    private findDaylight(): LightElement | null {
        return this.window === null ? null : (this.context.getScene()?.findDaylight(this.window.id) ?? null);
    }
}
