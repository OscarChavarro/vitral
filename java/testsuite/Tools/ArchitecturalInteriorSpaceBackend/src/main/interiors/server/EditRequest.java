package interiors.server;

import interiors.commands.Command;

/**
@param revision the one that who sends it has seen
@param action `undo` or `redo`; null when there is a command
*/
record EditRequest(Long revision, String action, Command command)
{
}
