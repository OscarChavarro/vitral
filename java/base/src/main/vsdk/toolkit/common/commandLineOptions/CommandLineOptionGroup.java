package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;

/**
A named, titled list of options. The options are members of the subclass,
which registers them with `addOption`; the group does not own them. A group
may apply only when a choice option has a given value (`setRequirement`):
its options given otherwise have no effect, and the parser warns about them.
*/
public class CommandLineOptionGroup
{
    private final String name;
    private final String title;
    /// BORROW: elements are members of the subclass of this group; they live as long as it.
    private final ArrayList<CommandLineOption> options;
    /// BORROW: option of a group of the caller, or null; must outlive this group.
    private ChoiceOption requirementSelectorRef;
    private int requirementValue;

    /**
    @param name short identifier of the group (used by the Markdown
    reference)
    @param title heading of the group in the help
    */
    public CommandLineOptionGroup(String name, String title)
    {
        this.name = name;
        this.title = title;
        this.options = new ArrayList<CommandLineOption>();
        this.requirementSelectorRef = null;
        this.requirementValue = 0;
    }

    protected void addOption(CommandLineOption option)
    {
        options.add(option);
    }

    /**
    The group applies only when `selector` has the value `value`
    */
    protected void setRequirement(ChoiceOption selector, int value)
    {
        requirementSelectorRef = selector;
        requirementValue = value;
    }

    public String getName()
    {
        return name;
    }

    public String getTitle()
    {
        return title;
    }

    public int getOptionCount()
    {
        return options.size();
    }

    public CommandLineOption getOption(int index)
    {
        return options.get(index);
    }

    public boolean hasRequirement()
    {
        return requirementSelectorRef != null;
    }

    /// BORROW (return): attribute `requirementSelectorRef`.
    public ChoiceOption getRequirementSelector()
    {
        return requirementSelectorRef;
    }

    public int getRequirementValue()
    {
        return requirementValue;
    }

    /**
    @return true when the group has no requirement or its selector has the
    required value
    */
    public boolean isApplicable()
    {
        return requirementSelectorRef == null || requirementSelectorRef.getValue() == requirementValue;
    }
}
