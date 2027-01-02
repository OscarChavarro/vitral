package interiors.server;

import java.io.Serial;

/** An answer that is not the one that was asked for */
class HttpProblem extends RuntimeException
{
    @Serial private static final long serialVersionUID = 1L;

    private final int status;
    private final String code;

    /** @param code name of the problem, for programs */
    HttpProblem(int status, String code, String message)
    {
        super(message);
        this.status = status;
        this.code = code;
    }

    int getStatus()
    {
        return status;
    }

    String getCode()
    {
        return code;
    }
}
