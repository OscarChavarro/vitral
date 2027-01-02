package interiors.mcp;

/**
What is answered to a message of an agent.

@param status the one of HTTP
@param body JSON, or null when there is nothing to say
*/
public record McpAnswer(int status, String body)
{
}
