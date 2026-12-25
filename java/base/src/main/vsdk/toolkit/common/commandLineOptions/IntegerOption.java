package vsdk.toolkit.common.commandLineOptions;

/**
An integer option, with an optional inclusive range or minimum
*/
public class IntegerOption extends CommandLineOption
{
    private final int defaultValue;
    private int value;
    private boolean ranged;
    private int minimum;
    private int maximum;
    private boolean bounded;

    public IntegerOption(String name, String valueName, String description, int defaultValue)
    {
        super(name, 1, valueName, description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
        this.ranged = false;
        this.minimum = 0;
        this.maximum = 0;
        this.bounded = false;
    }

    /**
    Values outside [minimum, maximum] are errors
    */
    public void setRange(int minimumValue, int maximumValue)
    {
        ranged = true;
        bounded = true;
        minimum = minimumValue;
        maximum = maximumValue;
    }

    /**
    Values below the minimum are errors (no maximum)
    */
    public void setMinimum(int minimumValue)
    {
        ranged = true;
        bounded = false;
        minimum = minimumValue;
    }

    /// BORROW: `valuesRef`: valid during the call.
    @Override
    protected boolean parseValues(String[] valuesRef, CommandLineDiagnostics diagnostics)
    {
        int[] parsed = new int[1];
        if ( !CommandLineValueParser.parseInteger(valuesRef[0], parsed) ) {
            reportValueError(diagnostics, "'" + valuesRef[0] + "' is not an integer");
            return false;
        }
        if ( ranged && (parsed[0] < minimum || (bounded && parsed[0] > maximum)) ) {
            if ( !bounded ) {
                reportValueError(diagnostics, valuesRef[0] + " is less than " + minimum);
                return false;
            }
            reportValueError(diagnostics, valuesRef[0] + " is outside [" + minimum + ", " + maximum + "]");
            return false;
        }
        value = parsed[0];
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

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        out.append(defaultValue);
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        out.append(value);
    }

    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        if ( ranged ) {
            out.append(indent);
            if ( !bounded ) {
                out.append("Minimum: ");
                out.append(minimum);
                out.append(".\n");
                return;
            }
            out.append("Range: ");
            out.append(minimum);
            out.append(" to ");
            out.append(maximum);
            out.append(".\n");
        }
    }

    @Override
    public String checkDeclaration()
    {
        if ( ranged && (defaultValue < minimum || (bounded && defaultValue > maximum)) ) {
            return "default value outside its range";
        }
        return "";
    }
}
