package options;

import vsdk.toolkit.common.commandLineOptions.CommandLineDiagnostics;
import vsdk.toolkit.common.commandLineOptions.CommandLineOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineValueParser;

/**
An option with one `HOST:PORT` value: the host is the text before the last
colon (not empty), the port the integer after it. Without a default.
*/
public class HostPortOption extends CommandLineOption
{
    private String host;
    private int port;

    public HostPortOption(String name, String description)
    {
        super(name, 1, "HOST:PORT", description);
        host = "";
        port = 0;
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        final String address = values[0];
        final int colon = address.lastIndexOf(':');
        if ( colon <= 0 ) {
            reportValueError(diagnostics, "needs HOST:PORT, not '" + address + "'");
            return false;
        }
        int[] parsedPort = {0};
        if ( !CommandLineValueParser.parseInteger(address.substring(colon + 1), parsedPort) ) {
            reportValueError(diagnostics, "needs a numeric port, not '" + address + "'");
            return false;
        }
        host = address.substring(0, colon);
        port = parsedPort[0];
        return true;
    }

    public String getHost()
    {
        return host;
    }

    public int getPort()
    {
        return port;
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
        out.append(host);
        out.append(':');
        out.append(port);
    }
}
