package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;

/**
An option that names a file and can be given several times: each one adds a
file (`--overlay a.png --overlay b.png`), in the order given. The default is
the empty list. `--print-configuration` writes the option once per file.
With `takeFilesUntilNextOption`, each time takes also the files that follow
(`--overlay a.png b.png`), and they are written after one option.
*/
public class FileListOption extends CommandLineOption
{
    private final ArrayList<String> files;
    private boolean openEnded;

    public FileListOption(String name, String description)
    {
        super(name, 1, "FILE", description);
        this.files = new ArrayList<String>();
        this.openEnded = false;
    }

    public void takeFilesUntilNextOption()
    {
        openEnded = true;
    }

    @Override
    public boolean isOpenEnded()
    {
        return openEnded;
    }

    /// BORROW: `valuesRef`: valid during the call.
    @Override
    protected boolean parseValues(String[] valuesRef, CommandLineDiagnostics diagnostics)
    {
        files.add(valuesRef[0]);
        return true;
    }

    public int getValueListSize()
    {
        return files.size();
    }

    public String getValueAt(int index)
    {
        return files.get(index);
    }

    @Override
    public boolean hasValue()
    {
        return files.size() > 0;
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        out.append(String.join(" ", files));
    }

    @Override
    public int getOccurrenceCount()
    {
        return getValueListSize();
    }

    @Override
    public void appendOccurrence(int index, StringBuilder out)
    {
        out.append(files.get(index));
    }

    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        out.append(indent);
        out.append(openEnded ? "Takes every file up to the next option.\n" : "Can be given several times.\n");
    }
}
