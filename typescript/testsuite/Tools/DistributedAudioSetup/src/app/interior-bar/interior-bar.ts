import {
    Component,
    DestroyRef,
    ElementRef,
    ViewEncapsulation,
    afterNextRender,
    computed,
    effect,
    inject,
    untracked,
    viewChild,
} from "@angular/core";
import { HtmlCommandButtonGroup, HtmlModePanel, type HtmlActionListener } from "@vitral/webgl";
import type { PropertyField } from "../../interiors/ElementFields";
import { InteriorState } from "../interior-state";
import { SetupState } from "../setup-state";

/**
The bar of the virtual world: the view at its left, the modes, the commands to edit, what the mode has, and the values of
what is selected. Its buttons are the ones of `interiorBar.json`, which Vitral draws.
*/
@Component({
    selector: "app-interior-bar",
    templateUrl: "./interior-bar.html",
    styleUrl: "./interior-bar.sass",
    // The buttons that Vitral draws have no attributes of Angular
    encapsulation: ViewEncapsulation.None,
    host: { "(document:keydown)": "onKeyDown($event)" },
})
export class InteriorBar {
    protected readonly state = inject(SetupState);
    private readonly interior = inject(InteriorState);
    private readonly editor = this.interior.editor;
    private readonly view = viewChild.required<ElementRef<HTMLElement>>("view");
    private readonly modes = viewChild.required<ElementRef<HTMLElement>>("modes");
    private readonly edit = viewChild.required<ElementRef<HTMLElement>>("edit");
    private readonly content = viewChild.required<ElementRef<HTMLElement>>("content");
    private parts: { update(): void }[] = [];

    protected readonly fields = computed(() => (this.interior.revision() >= 0 ? this.editor.getFields() : []));
    protected readonly fieldsTitle = computed(() =>
        this.interior.revision() >= 0 ? this.editor.getFieldsTitle() : "",
    );
    /** The name of the command in use and what it does */
    protected readonly description = computed(() => {
        this.interior.revision();
        const command = this.editor.getActiveCommand();
        const brief = command?.getBriefDescription() ?? "";
        return (command?.getName() ?? "") + (brief === "" ? "" : ". " + brief);
    });
    protected readonly hint = computed(() => {
        this.interior.revision();
        const notice = this.editor.getNotice();
        if (notice !== null && !this.editor.isHintAProblem()) {
            return notice;
        }
        const text = this.editor.getHint();
        return text === ""
            ? { text: this.state.hint(), isError: false }
            : { text, isError: this.editor.isHintAProblem() };
    });

    constructor() {
        let isAlive = true;
        inject(DestroyRef).onDestroy(() => (isAlive = false));
        afterNextRender(async () => {
            const gui = await this.editor.loadGui();
            if (!isAlive) {
                return;
            }
            const listener: HtmlActionListener = {
                actionPerformed: (event) => void this.editor.executeCommand(event.getActionCommand()),
            };
            const groups = ["ZOOM", "CAMERA", "WALLS"].map((name) => new HtmlCommandButtonGroup(gui, name, listener));
            const edit = new HtmlCommandButtonGroup(gui, "EDIT", listener);
            const panel = new HtmlModePanel(gui, gui.getModePanel("MODES")!, listener);
            this.view().nativeElement.replaceChildren(...groups.map((group) => group.getElement()));
            this.edit().nativeElement.replaceChildren(edit.getElement());
            this.modes().nativeElement.replaceChildren(panel.getModesElement());
            this.content().nativeElement.replaceChildren(panel.getContentElement());
            this.parts = [...groups, edit, panel];
            // The materials of an environment that was open before the bar
            this.editor.sessionChanged();
        });
        effect(() => {
            this.interior.revision();
            untracked(() => this.parts.forEach((part) => part.update()));
        });
    }

    /** The keys work wherever the focus is, but not while something is typed */
    protected onKeyDown(event: KeyboardEvent): void {
        const target = event.target as HTMLElement | null;
        const isField = target?.matches?.("input, select, textarea") ?? false;
        // The space and Enter press the button that has the focus
        const isPressing = target?.matches?.("button") === true && (event.key === "Enter" || event.key === " ");
        const isOfTheTabs = target?.matches?.("[role=tab], [role=separator], [role=treeitem]") ?? false;
        if (!event.defaultPrevented && !isField && !isPressing && !isOfTheTabs && this.editor.processKey(event)) {
            event.preventDefault();
        }
    }

    protected setNumber(field: PropertyField, input: HTMLInputElement): void {
        const value = input.valueAsNumber;
        if (Number.isFinite(value) && value >= (field.smallest ?? 0.0) && value <= (field.largest ?? Infinity)) {
            this.editor.setField(field.id, value);
        }
        this.restore(field, input);
    }

    protected setText(field: PropertyField, input: HTMLInputElement | HTMLSelectElement): void {
        this.editor.setField(field.id, input.value.trim());
        this.restore(field, input);
    }

    protected setFlag(field: PropertyField, input: HTMLInputElement): void {
        this.editor.setField(field.id, input.checked);
    }

    /** What was refused goes back to the value of before, when the answer arrives */
    private restore(field: PropertyField, input: HTMLInputElement | HTMLSelectElement): void {
        void this.editor.session.settle().then(() => {
            const now = this.editor.getFields().find((each) => each.id === field.id);
            if (now !== undefined) {
                input.value = String(now.value);
            }
        });
    }
}
