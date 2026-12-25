package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;

/**
A comma-separated list of choices, each one given at most once
*/
public class ChoiceListOption extends CommandLineOption
{
    /// BORROW: static table of the program; must outlive this option.
    private final CommandLineChoice[] choicesRef;
    private ArrayList<Integer> values;

    /// BORROW: `choicesRef`: kept in attribute `choicesRef` (see its owner).
    public ChoiceListOption(
        String name,
        String valueName,
        String description,
        CommandLineChoice[] choicesRef)
    {
        super(name, 1, valueName, description);
        this.choicesRef = choicesRef.clone();
        this.values = new ArrayList<Integer>();
    }

    private int findChoice(String name)
    {
        for ( int i = 0; i < choicesRef.length; i++ ) {
            if ( name.equals(choicesRef[i].getName()) ) {
                return i;
            }
        }
        return -1;
    }

    /// BORROW: `textsRef`: valid during the call.
    @Override
    protected boolean parseValues(String[] textsRef, CommandLineDiagnostics diagnostics)
    {
        ArrayList<Integer> parsed = new ArrayList<Integer>();
        final String text = textsRef[0];
        int begin = 0;
        while ( begin <= text.length() ) {
            int comma = text.indexOf(',', begin);
            if ( comma < 0 ) {
                comma = text.length();
            }
            final String name = text.substring(begin, comma);
            final int index = findChoice(name);
            if ( index < 0 ) {
                StringBuilder problem = new StringBuilder();
                problem.append("'");
                problem.append(name);
                problem.append("' is not one of ");
                for ( int i = 0; i < choicesRef.length; i++ ) {
                    if ( i > 0 ) {
                        problem.append(", ");
                    }
                    problem.append(choicesRef[i].getName());
                }
                reportValueError(diagnostics, problem.toString());
                return false;
            }
            if ( parsed.contains(choicesRef[index].getValue()) ) {
                reportValueError(diagnostics, "'" + name + "' is given twice");
                return false;
            }
            parsed.add(choicesRef[index].getValue());
            begin = comma + 1;
        }
        values = parsed;
        return true;
    }

    public int getValueListSize()
    {
        return values.size();
    }

    public int getValueAt(int index)
    {
        return values.get(index);
    }

    public boolean containsValue(int choiceValue)
    {
        return values.contains(choiceValue);
    }

    @Override
    public boolean hasValue()
    {
        return values.size() > 0;
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        for ( int i = 0; i < values.size(); i++ ) {
            if ( i > 0 ) {
                out.append(',');
            }
            /// BORROW: element of `choicesRef`; valid in this loop.
            for ( CommandLineChoice choiceRef : choicesRef ) {
                if ( choiceRef.getValue() == values.get(i) ) {
                    out.append(choiceRef.getName());
                    break;
                }
            }
        }
    }

    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        CommandLineChoiceTable.append(out, indent, markdown, choicesRef);
    }
}
