package interiors.commands;

import interiors.model.Environment;

/**
What a command would change, when it is accepted.

@param after the environment that it would make
*/
public record CommandCheck(CommandResult result, Environment after)
{
}
