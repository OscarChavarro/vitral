import { Component, computed, inject } from "@angular/core";
import type { RoomTool } from "../../room/RoomView";
import type { WorldName } from "../../room/WebGLRoomRenderer";
import { SetupState } from "../setup-state";

interface ToolButton {
    readonly tool: RoomTool;
    readonly title: string;
    /** The outline of its icon, in a square of 24 units */
    readonly outline: string;
}

const PLACING_TOOLS: Readonly<Record<WorldName, readonly ToolButton[]>> = {
    real: [
        {
            tool: "loudspeaker",
            title: "Put loudspeakers",
            outline:
                "M4 3.5h16v17H4zM5.8 12a6.2 6.2 0 1 0 12.4 0a6.2 6.2 0 1 0-12.4 0M10 12a2 2 0 1 0 4 0a2 2 0 1 0-4 0",
        },
        {
            tool: "microphone",
            title: "Put microphones",
            outline: "M8.5 5.5a3.5 3.5 0 0 1 7 0v5a3.5 3.5 0 0 1-7 0zM5 11a7 7 0 0 0 14 0M12 18v4M8 22h8",
        },
    ],
    virtual: [
        {
            tool: "virtualSource",
            title: "Put sources of sound",
            outline:
                "M9 12a3 3 0 1 0 6 0a3 3 0 1 0-6 0M7 7a7 7 0 0 0 0 10M17 7a7 7 0 0 1 0 10M4.2 4.2a11 11 0 0 0 0 15.6M19.8 4.2a11 11 0 0 1 0 15.6",
        },
        {
            tool: "virtualMicrophone",
            title: "Put microphones",
            outline: "M13.2 5.4a3.8 3.8 0 1 1 5.4 5.4zM12.6 6.2L4 17.5 6.5 20l11.3-8.6M6.5 20c1.5 2 4 1.5 5-1",
        },
        {
            tool: "head",
            title: "Put heads, with a microphone in each ear",
            outline:
                "M6 11a6 6.5 0 0 1 12 0v2.5a6 6.5 0 0 1-12 0zM6 10H4.5a1 1 0 0 0-1 1v2.5a1 1 0 0 0 1 1H6M18 10h1.5a1 1 0 0 1 1 1v2.5a1 1 0 0 1-1 1H18M10.5 15.5h3",
        },
    ],
};

const SELECTING_TOOLS: readonly ToolButton[] = [
    { tool: "select", title: "Select", outline: "M6 3v16l4-4 3 6.5 2.6-1.2-3-6.3H18z" },
    {
        tool: "translate",
        title: "Select and move",
        outline: "M12 2.5v19M2.5 12h19M9 5.5l3-3 3 3M9 18.5l3 3 3-3M5.5 9l-3 3 3 3M18.5 9l3 3-3 3",
    },
    { tool: "rotate", title: "Select and rotate", outline: "M19.5 8.5A8.5 8.5 0 1 0 20.5 12M20 3.5v5.2h-5.2" },
];

/** The tools of the world that is shown: the ones for what it has, and then the ones that put something new */
@Component({
    selector: "app-tool-bar",
    templateUrl: "./tool-bar.html",
    styleUrl: "./tool-bar.sass",
})
export class ToolBar {
    protected readonly state = inject(SetupState);
    protected readonly groups = computed(() => [SELECTING_TOOLS, PLACING_TOOLS[this.state.world()]]);
}
