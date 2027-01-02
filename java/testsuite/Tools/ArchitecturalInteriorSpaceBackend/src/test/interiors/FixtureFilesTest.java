package interiors;

import static org.assertj.core.api.Assertions.assertThat;

import interiors.commands.CommandResult;
import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import interiors.model.Opening;
import interiors.model.Room;
import interiors.rules.OpeningSide;
import java.util.Map;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

/** The environments of etc/fixtures are what their commands make */
class FixtureFilesTest
{
    @ParameterizedTest
    @ValueSource(strings = {"box", "rooms", "suite", "classroom", "office"})
    void given_theCommandsOfAFixture_when_executed_then_giveItsEnvironment(String name)
    {
        // 1. Arrange
        EnvironmentHistory history = Fixtures.empty();

        // Action
        CommandResult result = history.execute(JsonFormat.readCommand(Fixtures.file(name + ".commands.json")));

        // Assert
        String expected = Fixtures.file(name + ".environment.json");
        assertThat(JsonFormat.write(history.getEnvironment())).isEqualTo(expected);
        assertThat(JsonFormat.readEnvironment(expected)).isEqualTo(history.getEnvironment());
        int noticeCount = Map.of("suite", 7, "classroom", 3, "office", 2).getOrDefault(name, 0);
        assertThat(result.notices()).hasSize(noticeCount).allMatch(
            notice -> notice.endsWith("leads to the outside") || notice.contains("no room is in front of it"));
    }

    @Test
    void given_rooms_when_theDoorIsFollowed_then_itGoesThroughOneWallToTheOtherRoom()
    {
        EnvironmentHistory history = Fixtures.empty();
        history.execute(JsonFormat.readCommand(Fixtures.file("rooms.commands.json")));
        Opening door = history.getEnvironment().list(Opening.class).get(0);

        OpeningSide side = OpeningSide.of(history.getEnvironment(), door);

        assertThat(side.space()).isEqualTo("room-2");
        assertThat(side.depth()).isEqualTo(history.getEnvironment().wallThickness());
        assertThat(history.getEnvironment().list(Room.class)).hasSize(2);
    }
}
