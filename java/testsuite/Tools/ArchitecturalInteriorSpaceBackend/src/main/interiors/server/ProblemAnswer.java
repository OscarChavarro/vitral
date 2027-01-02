package interiors.server;

import java.util.List;

/**
The body of an answer with a problem.

@param problem name of the rule or of the problem, for programs
@param elements who causes it; empty when it is not of an element
@param revision the last one, when the one that was sent is old or has no mesh; null for the others
*/
record ProblemAnswer(String problem, String message, List<String> elements, Long revision)
{
}
