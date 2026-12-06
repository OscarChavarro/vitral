package vsdk.toolkit.gui.controllers;

import java.util.ArrayList;
import java.util.List;

/** A viewer that writes down each command it receives, in order. */
final class RecordingGuiViewer implements GuiViewerController
{
    private final List<String> calls = new ArrayList<>();

    @Override
    public void selectElement(String elementName, String type)
    {
        calls.add("select " + elementName + " " + type);
    }

    @Override
    public void unselectAllElements()
    {
        calls.add("unselect");
    }

    public List<String> getCalls()
    {
        return calls;
    }
}
