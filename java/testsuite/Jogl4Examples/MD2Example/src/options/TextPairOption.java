package options;

import vsdk.toolkit.common.commandLineOptions.CommandLineDiagnostics;
import vsdk.toolkit.common.commandLineOptions.CommandLineOption;

/**
An option with two text values (as `--select NAME TYPE`). Without a default.
*/
public class TextPairOption extends CommandLineOption
{
    private String first;
    private String second;

    /**
    @param valueNames the names of both values, separated by a space
    */
    public TextPairOption(String name, String valueNames, String description)
    {
        super(name, 2, valueNames, description);
        first = "";
        second = "";
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        first = values[0];
        second = values[1];
        return true;
    }

    public String getFirst()
    {
        return first;
    }

    public String getSecond()
    {
        return second;
    }

    @Override
    public boolean hasValue()
    {
        return isGiven();
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        out.append(first);
        out.append(' ');
        out.append(second);
    }
}
