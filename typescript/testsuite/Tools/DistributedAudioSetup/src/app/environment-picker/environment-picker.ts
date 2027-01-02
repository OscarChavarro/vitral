import { Component, computed, effect, inject, signal } from "@angular/core";
import { InteriorState } from "../interior-state";

/** Opens or makes the environment of the virtual world, and tells when there is no backend to keep it */
@Component({
    selector: "app-environment-picker",
    templateUrl: "./environment-picker.html",
    styleUrl: "./environment-picker.sass",
})
export class EnvironmentPicker {
    /** As the backend accepts them */
    protected static readonly NAME = /^[A-Za-z0-9_-]{1,64}$/;
    private static readonly LAST_KEY = "interiors.lastEnvironment";
    private readonly interior = inject(InteriorState);
    private readonly session = this.interior.editor.session;

    protected readonly isNaming = signal(false);
    protected readonly problem = signal<string | null>(null);
    protected readonly isReady = computed(() => this.interior.revision() >= 0 && this.session.isReady());
    protected readonly names = computed(() => (this.interior.revision() >= 0 ? this.session.getNames() : []));
    protected readonly current = computed(() =>
        this.interior.revision() >= 0 ? (this.session.getState()?.name ?? "") : "",
    );

    /** Nothing was opened nor asked yet */
    private isWaiting = true;

    constructor() {
        // The one of the last time is opened as soon as the backend gives its list
        effect(() => {
            const current = this.current();
            const last = localStorage.getItem(EnvironmentPicker.LAST_KEY);
            if (current !== "") {
                this.isWaiting = false;
                localStorage.setItem(EnvironmentPicker.LAST_KEY, current);
            } else if (this.isWaiting && last !== null && this.names().includes(last)) {
                this.isWaiting = false;
                this.open(last);
            }
        });
    }

    protected open(name: string): void {
        if (name !== "") {
            void this.session.open(name);
        }
    }

    protected startNaming(): void {
        this.isWaiting = false;
        this.problem.set(null);
        this.isNaming.set(true);
    }

    protected stopNaming(event?: Event): void {
        event?.stopPropagation();
        this.isNaming.set(false);
    }

    protected async create(event: Event, field: HTMLInputElement): Promise<void> {
        event.preventDefault();
        const name = field.value.trim();
        if (!EnvironmentPicker.NAME.test(name)) {
            this.problem.set("Use letters without accents, digits, - and _, without spaces.");
        } else if (this.names().includes(name)) {
            this.problem.set("There is already an environment with that name.");
        } else if (await this.session.create(name)) {
            this.isNaming.set(false);
        }
    }
}
