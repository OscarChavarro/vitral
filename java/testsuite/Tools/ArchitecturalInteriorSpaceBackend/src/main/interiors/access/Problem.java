package interiors.access;

import interiors.io.JsonFormat;
import interiors.radiosity.RadiosityException;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import interiors.shape.ShellException;
import interiors.store.StaleRevisionException;
import interiors.store.StoreException;
import java.util.List;

/**
Why something that was asked for was not done, in the same way for the page and for the agents.

@param status the one of HTTP
@param code name of the rule or of the problem, for programs
@param elements who causes it; empty when it is not of an element
@param revision the last one, when the one that was sent is old; null for the others
*/
public record Problem(int status, String code, String message, List<String> elements, Long revision)
{
    public static final int INTERNAL = 500;

    public static Problem of(int status, String code, String message)
    {
        return new Problem(status, code, message, List.of(), null);
    }

    /** @return the one of an exception; what nobody expects is an internal error, without its details */
    public static Problem of(RuntimeException cause)
    {
        if ( cause instanceof StaleRevisionException stale ) {
            return new Problem(409, "staleRevision", stale.getMessage(), List.of(), stale.getRevision());
        }
        if ( cause instanceof InvalidCommandException invalid ) {
            return new Problem(invalid.getRule() == Rule.MALFORMED ? 400 : 422,
                JsonFormat.nameOf(invalid.getRule()), invalid.getMessage(), invalid.getElements(), null);
        }
        if ( cause instanceof ShellException shell ) {
            return new Problem(422, "noModel", shell.getMessage(), shell.getElements(), null);
        }
        if ( cause instanceof ReadOnlyException ) {
            return of(403, "readOnly", cause.getMessage());
        }
        if ( cause instanceof RadiosityException radiosity ) {
            return switch ( radiosity.getReason() ) {
                case NO_LIGHTS -> of(422, "noLights", radiosity.getMessage());
                case NO_SOLVER -> of(503, "noSolver", radiosity.getMessage());
                case TOO_MANY_JOBS -> of(503, "tooManyJobs", radiosity.getMessage());
                case NO_IMAGE -> of(503, "noImage", radiosity.getMessage());
            };
        }
        if ( cause instanceof StoreException store ) {
            return switch ( store.getReason() ) {
                case WRONG_NAME -> of(400, "wrongName", store.getMessage());
                case UNKNOWN -> of(404, "unknownEnvironment", store.getMessage());
                case ALREADY_EXISTS -> of(409, "alreadyExists", store.getMessage());
                case DAMAGED -> of(INTERNAL, "damagedFile", store.getMessage());
                case NOT_SAVED -> of(INTERNAL, "notSaved", store.getMessage());
                case NOT_READ -> of(INTERNAL, "notRead", store.getMessage());
            };
        }
        return of(INTERNAL, "internalError", "The backend failed; its output says why");
    }
}
