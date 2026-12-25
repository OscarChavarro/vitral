package vsdk.toolkit.gui.controllers;

import java.util.Objects;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
One request of a viewer to its host, the converse of `GuiViewerCommand`, as
it travels between processes: one JSON object per line (NDJSON, UTF-8, `\n`
after it), with its fields in this order:

<pre>
{"request":"unselectAllElementsRequested"}
{"request":"selectElementRequested","elementName":"wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]","type":"Vector2Di"}
</pre>

`fromJson` never throws: a line that is not a JSON object, has no request,
names an unknown request or lacks a field gives null and a warning in
`Logger`, so every port of Vitral behaves the same with a malformed line.
*/
public final class GuiViewerRequest
{
    /** The name of `GuiViewerListener.unselectAllElementsRequested` in the messages. */
    public static final String UNSELECT_ALL_ELEMENTS_REQUESTED =
        "unselectAllElementsRequested";
    /** The name of `GuiViewerListener.selectElementRequested` in the messages. */
    public static final String SELECT_ELEMENT_REQUESTED = "selectElementRequested";

    private static final ObjectMapper MAPPER = new ObjectMapper();

    private final String request;
    private final String elementName;
    private final String type;

    private GuiViewerRequest(String request, String elementName, String type)
    {
        this.request = request;
        this.elementName = elementName;
        this.type = type;
    }

    /** The request that calls `unselectAllElementsRequested()`. */
    public static GuiViewerRequest unselectAllElementsRequested()
    {
        return new GuiViewerRequest(UNSELECT_ALL_ELEMENTS_REQUESTED, null, null);
    }

    /** The request that calls `selectElementRequested(elementName, type)`. */
    public static GuiViewerRequest selectElementRequested(String elementName,
        String type)
    {
        return new GuiViewerRequest(SELECT_ELEMENT_REQUESTED, elementName, type);
    }

    /** `UNSELECT_ALL_ELEMENTS_REQUESTED` or `SELECT_ELEMENT_REQUESTED`. */
    public String getRequest()
    {
        return request;
    }

    /** The path of the element; null for `UNSELECT_ALL_ELEMENTS_REQUESTED`. */
    public String getElementName()
    {
        return elementName;
    }

    /** The type of the element; null for `UNSELECT_ALL_ELEMENTS_REQUESTED`. */
    public String getType()
    {
        return type;
    }

    /** Calls the method of the listener this request names. */
    /// BORROW: `listenerRef`: valid during the call.
    public void applyTo(GuiViewerListener listenerRef)
    {
        if ( SELECT_ELEMENT_REQUESTED.equals(request) ) {
            listenerRef.selectElementRequested(elementName, type);
        }
        else {
            listenerRef.unselectAllElementsRequested();
        }
    }

    /** The request as a JSON object in one line, without its line end. */
    public String toJson()
    {
        StringBuilder json = new StringBuilder(96);

        GuiViewerCommand.appendText(json.append("{\"request\":"), request);
        if ( SELECT_ELEMENT_REQUESTED.equals(request) ) {
            GuiViewerCommand.appendText(json.append(",\"elementName\":"), elementName);
            GuiViewerCommand.appendText(json.append(",\"type\":"), type);
        }
        return json.append('}').toString();
    }

    /**
    @param line one line of NDJSON, with or without its line end
    @return the request of the line, or null (with a warning in `Logger`)
    when it is not a JSON object, has no request, names an unknown one or
    lacks a field
    */
    /// OWN (return): new object; the caller holds it.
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
        if ( UNSELECT_ALL_ELEMENTS_REQUESTED.equals(request.asText()) ) {
            return unselectAllElementsRequested();
        }
        if ( !SELECT_ELEMENT_REQUESTED.equals(request.asText()) ) {
            return reject(line, "the request is unknown");
        }
        JsonNode elementName = root.get("elementName");
        JsonNode type = root.get("type");
        if ( elementName == null || !elementName.isTextual() ||
             type == null || !type.isTextual() ) {
            return reject(line, "elementName or type is missing");
        }
        return selectElementRequested(elementName.asText(), type.asText());
    }

    /// BORROW (return): always null.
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
        return request.equals(that.request) &&
            Objects.equals(elementName, that.elementName) &&
            Objects.equals(type, that.type);
    }

    @Override
    public int hashCode()
    {
        return Objects.hash(request, elementName, type);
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
