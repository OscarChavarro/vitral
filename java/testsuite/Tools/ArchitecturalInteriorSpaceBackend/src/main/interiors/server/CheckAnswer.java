package interiors.server;

import interiors.commands.CommandCheck;
import interiors.commands.CommandResult;
import interiors.model.Environment;
import interiors.rules.PlanOutline;
import java.util.List;
import java.util.Optional;
import java.util.stream.Stream;

/**
@param result what the command would change
@param outlines where the new elements and the ones that change would be: several for what has parts
*/
record CheckAnswer(CommandResult result, List<PlanOutline> outlines)
{
    static CheckAnswer of(CommandCheck check)
    {
        Environment after = check.after();
        return new CheckAnswer(check.result(),
            Stream.concat(check.result().added().stream(), check.result().updated().stream())
                .map(after::find).flatMap(Optional::stream)
                .flatMap(element -> PlanOutline.listParts(after, element).stream()).toList());
    }
}
