package interiors.model;

import java.util.List;

/**
Microphones that move and turn as one body.

@param members their ids; the ears of a head are the left one and the right one
@param head the place of a head, between its ears; null for the other sets, whose place is the middle of
their microphones
*/
public record MicrophoneSet(String id, String name, List<String> members, HeadPlace head) implements Element
{
    public MicrophoneSet
    {
        members = List.copyOf(members);
    }

    public MicrophoneSet withMembers(List<String> newMembers)
    {
        return new MicrophoneSet(id, name, newMembers, head);
    }

    public MicrophoneSet withHead(HeadPlace newHead)
    {
        return new MicrophoneSet(id, name, members, newHead);
    }
}
