package vsdk.toolkit.gui.controllers;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
The `GuiViewerListener` of a host in another process: it appends each
request of the viewer to an NDJSON file as a `GuiViewerRequest` line, which
the host polls, as the viewer polls the commands of the host with
`GuiViewerCommandFilePoller`. The file is opened, written and closed for
each request, so the host reads complete lines; it needs no threads nor
network, so it works on every platform of Vitral.

An error writing the file gives a warning in `Logger`, never an exception:
the viewer goes on without its host.
*/
public class GuiViewerRequestFileWriter implements GuiViewerListener
{
    private final File file;

    public GuiViewerRequestFileWriter(File file)
    {
        this.file = file;
    }

    /** Appends the line of a request, with its `\n`, to the file. */
    public void write(GuiViewerRequest request)
    {
        byte[] line = (request.toJson() + "\n")
            .getBytes(StandardCharsets.UTF_8);
        /// OWN: `out`: used only in this method; released at its end.
        try ( FileOutputStream out = new FileOutputStream(file, true) ) {
            out.write(line);
        }
        catch ( IOException e ) {
            Logger.reportMessage(null, VSDK.WARNING,
                "GuiViewerRequestFileWriter.write", "Cannot write the request " +
                request.toJson() + " to " + file.getPath() + ": " +
                e.getMessage());
        }
    }

    @Override
    public void unselectAllElementsRequested()
    {
        write(GuiViewerRequest.unselectAllElementsRequested());
    }

    @Override
    public void selectElementRequested(String elementName, String type)
    {
        write(GuiViewerRequest.selectElementRequested(elementName, type));
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
