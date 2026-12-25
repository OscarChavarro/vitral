package vsdk.toolkit.common.commandLineOptions;

/**
One value from a table of choices. The value is the `int` of the choice,
which the declaring class turns into its enumeration.
*/
public class ChoiceOption extends CommandLineOption
{
    /// BORROW: static table of the program; must outlive this option.
    private final CommandLineChoice[] choicesRef;
    private final int defaultValue;
    private int value;

    /**
    @param choicesRef table of choices (a private static table of the declaring
    class)
    @param defaultValue the `value` of one of the choices
    */
    /// BORROW: `choicesRef`: kept in attribute `choicesRef` (see its owner).
    public ChoiceOption(
        String name,
        String valueName,
        String description,
        CommandLineChoice[] choicesRef,
        int defaultValue)
    {
        super(name, 1, valueName, description);
        this.choicesRef = choicesRef.clone();
        this.defaultValue = defaultValue;
        this.value = defaultValue;
    }

    /**
    @return the index of the choice called `name`, or -1
    */
    public int findChoice(String name)
    {
        for ( int i = 0; i < choicesRef.length; i++ ) {
            if ( name.equals(choicesRef[i].getName()) ) {
                return i;
            }
        }
        return -1;
    }

    /**
    Appends the names of the choices separated by ", "
    */
    public void appendChoiceNames(StringBuilder out)
    {
        for ( int i = 0; i < choicesRef.length; i++ ) {
            if ( i > 0 ) {
                out.append(", ");
            }
            out.append(choicesRef[i].getName());
        }
    }

    /// BORROW: `valuesRef`: valid during the call.
    @Override
    protected boolean parseValues(String[] valuesRef, CommandLineDiagnostics diagnostics)
    {
        final int index = findChoice(valuesRef[0]);
        if ( index < 0 ) {
            StringBuilder problem = new StringBuilder();
            problem.append("'");
            problem.append(valuesRef[0]);
            problem.append("' is not one of ");
            appendChoiceNames(problem);
            reportValueError(diagnostics, problem.toString());
            return false;
        }
        value = choicesRef[index].getValue();
        return true;
    }

    public int getValue()
    {
        return value;
    }

    public int getDefaultValue()
    {
        return defaultValue;
    }

    public int getChoiceCount()
    {
        return choicesRef.length;
    }

    public CommandLineChoice getChoice(int index)
    {
        return choicesRef[index];
    }

    /**
    @return the name of the choice with the given value, or null
    */
    public String getChoiceName(int choiceValue)
    {
        /// BORROW: element of `choicesRef`; valid in this loop.
        for ( CommandLineChoice choiceRef : choicesRef ) {
            if ( choiceRef.getValue() == choiceValue ) {
                return choiceRef.getName();
            }
        }
        return null;
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        final String name = getChoiceName(defaultValue);
        if ( name != null ) {
            out.append(name);
        }
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        final String name = getChoiceName(value);
        if ( name != null ) {
            out.append(name);
        }
    }

    /**
    One line per choice: its name, padded to the longest name, and its
    description
    */
    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        CommandLineChoiceTable.append(out, indent, markdown, choicesRef);
    }

    @Override
    public String checkDeclaration()
    {
        if ( getChoiceName(defaultValue) == null ) {
            return "default value is not one of the choices";
        }
        for ( int i = 0; i < choicesRef.length; i++ ) {
            for ( int j = i + 1; j < choicesRef.length; j++ ) {
                if ( choicesRef[i].getName().equals(choicesRef[j].getName()) ) {
                    return "choice '" + choicesRef[i].getName() + "' declared twice";
                }
            }
        }
        return "";
    }
}
