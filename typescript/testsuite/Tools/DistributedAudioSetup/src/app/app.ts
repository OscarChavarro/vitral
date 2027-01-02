import { Component, inject } from "@angular/core";
import { InteriorBar } from "./interior-bar/interior-bar";
import { RoomPanel } from "./room-panel/room-panel";
import { SetupState } from "./setup-state";
import { SoundTree } from "./sound-tree/sound-tree";
import { SplitPane } from "./split-pane/split-pane";
import { ToolBar } from "./tool-bar/tool-bar";

@Component({
    selector: "app-root",
    imports: [InteriorBar, RoomPanel, SoundTree, SplitPane, ToolBar],
    templateUrl: "./app.html",
    styleUrl: "./app.sass",
    host: { "(document:keydown.escape)": "state.tool.set('select')" },
})
export class App {
    protected readonly state = inject(SetupState);
}
