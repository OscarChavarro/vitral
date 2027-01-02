package interiors.mcp;

import com.fasterxml.jackson.databind.node.ObjectNode;
import java.io.Serial;

/** A message that is not of the protocol. What a tool cannot do is not one of these: it is a result of the tool */
final class McpProblem extends RuntimeException
{
    static final int PARSE_ERROR = -32700;
    static final int INVALID_REQUEST = -32600;
    static final int METHOD_NOT_FOUND = -32601;
    static final int INVALID_PARAMS = -32602;
    static final int HEADER_MISMATCH = -32020;
    static final int UNSUPPORTED_VERSION = -32022;

    @Serial private static final long serialVersionUID = 1L;

    private final int status;
    private final int code;
    private final transient ObjectNode data;

    /**
    @param status the one of HTTP
    @param code the one of JSON-RPC
    */
    McpProblem(int status, int code, String message)
    {
        this(status, code, message, null);
    }

    /** @param data what a program needs to correct it; null for the others */
    McpProblem(int status, int code, String message, ObjectNode data)
    {
        super(message);
        this.status = status;
        this.code = code;
        this.data = data;
    }

    int getStatus()
    {
        return status;
    }

    int getCode()
    {
        return code;
    }

    ObjectNode getData()
    {
        return data;
    }
}
