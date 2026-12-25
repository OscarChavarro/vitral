import type { ChoiceOption } from "./ChoiceOption.js";
import type { CommandLineOption } from "./CommandLineOption.js";

/**
A named group of options, listed together in the help. A program declares
one subclass per group: the options are private members of the subclass,
registered with `addOption` in its constructor (the group does not own
them), and the subclass offers getters and methods that write the values
to the program's configuration objects.

A group may apply only when a choice option, the selector of a module, has
a given value (`setRequirement`): its options are then the module's options,
and the parser warns when one of them is given while another module is
selected.
*/
export class CommandLineOptionGroup {
    private readonly name: string;
    private readonly title: string;
    /// BORROW: elements are members of the subclass of this group; they live as long as it
    private readonly options: CommandLineOption[] = [];
    /// BORROW: option of a group of the caller, or null; must outlive this group
    private requirementSelectorRef: ChoiceOption | null = null;
    private requirementValue = 0;

    /**
    @param name short identifier of the group (used by the Markdown
    reference)
    @param title heading of the group in the help
    */
    public constructor(name: string, title: string) {
        this.name = name;
        this.title = title;
    }

    protected addOption(option: CommandLineOption): void {
        this.options.push(option);
    }

    /**
    The group applies only when `selector` has the value `value`
    */
    protected setRequirement(selector: ChoiceOption, value: number): void {
        this.requirementSelectorRef = selector;
        this.requirementValue = value;
    }

    public getName(): string {
        return this.name;
    }

    public getTitle(): string {
        return this.title;
    }

    public getOptionCount(): number {
        return this.options.length;
    }

    public getOption(index: number): CommandLineOption {
        const option = this.options[index];
        if (option === undefined) {
            throw new RangeError("option index " + index + " outside the group '" + this.name + "'");
        }
        return option;
    }

    public hasRequirement(): boolean {
        return this.requirementSelectorRef !== null;
    }

    /// BORROW (return): attribute `requirementSelectorRef`
    public getRequirementSelector(): ChoiceOption | null {
        return this.requirementSelectorRef;
    }

    public getRequirementValue(): number {
        return this.requirementValue;
    }

    /**
    @return true when the group has no requirement or its selector has the
    required value
    */
    public isApplicable(): boolean {
        return this.requirementSelectorRef === null || this.requirementSelectorRef.getValue() === this.requirementValue;
    }
}
