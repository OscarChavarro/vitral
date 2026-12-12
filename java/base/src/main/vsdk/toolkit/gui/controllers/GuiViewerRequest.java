package vsdk.toolkit.gui.controllers;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
One request of a viewer to its host, the converse of `GuiViewerCommand`, as
it travels between processes: one JSON object per line (NDJSON, UTF-8, `\n`
after it):

<pre>
{"request":"unselectAllElementsRequested"}
</pre>

`fromJson` never throws: a line that is not a JSON object, has no request
or names an unknown request gives null and a warning in `Logger`, so every
port of Vitral behaves the same with a malformed line.
*/
public final class GuiViewerRequest
{
    /** The name of `GuiViewerListener.unselectAllElementsRequested` in the messages. */
    public static final String UNSELECT_ALL_ELEMENTS_REQUESTED =
        "unselectAllElementsRequested";

    private static final ObjectMapper MAPPER = new ObjectMapper();

    private final String request;

    private GuiViewerRequest(String request)
    {
        this.request = request;
    }

    /** The request that calls `unselectAllElementsRequested()`. */
    public static GuiViewerRequest unselectAllElementsRequested()
    {
        return new GuiViewerRequest(UNSELECT_ALL_ELEMENTS_REQUESTED);
    }

    /** `UNSELECT_ALL_ELEMENTS_REQUESTED`. */
    public String getRequest()
    {
        return request;
    }

    /** Calls the method of the listener this request names. */
    public void applyTo(GuiViewerListener listener)
    {
        listener.unselectAllElementsRequested();
    }

    /** The request as a JSON object in one line, without its line end. */
    public String toJson()
    {
        return "{\"request\":\"" + request + "\"}";
    }

    /**
    @param line one line of NDJSON, with or without its line end
    @return the request of the line, or null (with a warning in `Logger`)
    when it is not a JSON object, has no request or names an unknown one
    */
    public static GuiViewerRequest fromJson(String line)
    {
        JsonNode root;

        try {
            root = line == null ? null : MAPPER.readTree(line);
        }
        catch ( Exception e ) {
            root = null;
        }
        if ( root == null || !root.isObject() ) {
            return reject(line, "it is not a JSON object");
        }
        JsonNode request = root.get("request");
        if ( request == null || !request.isTextual() ) {
            return reject(line, "it has no request");
        }
        if ( !UNSELECT_ALL_ELEMENTS_REQUESTED.equals(request.asText()) ) {
            return reject(line, "the request is unknown");
        }
        return unselectAllElementsRequested();
    }

    private static GuiViewerRequest reject(String line, String reason)
    {
        Logger.reportMessage(null, VSDK.WARNING, "GuiViewerRequest.fromJson",
            "Ignoring the request line \"" + line + "\": " + reason);
        return null;
    }

    @Override
    public boolean equals(Object other)
    {
        if ( this == other ) {
            return true;
        }
        if ( !(other instanceof GuiViewerRequest that) ) {
            return false;
        }
        return request.equals(that.request);
    }

    @Override
    public int hashCode()
    {
        return request.hashCode();
    }

    @Override
    public String toString()
    {
        return toJson();
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
