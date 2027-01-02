package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.catchThrowableOfType;
import static org.assertj.core.api.Assertions.within;

import interiors.commands.EnvironmentHistory;
import interiors.model.Microphone;
import interiors.model.MicrophoneSet;
import interiors.model.Orientation;
import interiors.model.Position;
import interiors.model.SoundSource;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import interiors.store.SoundFolder;
import java.io.IOException;
import java.net.URI;
import java.nio.file.Files;
import java.nio.file.Path;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** The sources with their files, and the microphones with their sets */
class SoundTest
{
    private static final String AXIS = ",'axis':{'x':%s,'y':%s,'z':%s}}";

    @TempDir
    private Path folder;

    private static EnvironmentHistory withSource(String orientation)
    {
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'source_add','position':{'x':1,'y':2,'z':1.5},'orientation':" +
            orientation + "}");
        return history;
    }

    private static Orientation turnSource(EnvironmentHistory history, double angle, String x, String y, String z)
    {
        Fixtures.execute(history, "{'command':'element_turn','element':'source-1','angle':" + angle +
            AXIS.formatted(x, y, z));
        return history.getEnvironment().find("source-1", SoundSource.class).orElseThrow().orientation();
    }

    private static Matrix4x4d matrixOf(Orientation orientation)
    {
        return new Matrix4x4d().eulerAnglesRotation(Math.toRadians(orientation.yaw()),
            Math.toRadians(orientation.pitch()), Math.toRadians(orientation.roll()));
    }

    private static void assertPlace(Position place, double x, double y, double z)
    {
        assertThat(new double[] {place.x(), place.y(), place.z()}).containsExactly(new double[] {x, y, z},
            within(1.0e-6));
    }

    @ParameterizedTest
    @CsvSource({
        "0, 0, 0, 30, 0, 0, 1", "0, 0, 0, 90, 0, -1, 0", "0, 0, 0, -90, 0, -1, 0", "40, 20, -30, 75, 1, 2, 3",
        "200, -60, 170, 180, 0, 1, 1", "10, 90, 0, 45, 0, 0, 2", "10, -90, 0, 45, 1, 0, 0"})
    void given_aSource_when_turnedAroundAnAxis_then_itsAnglesAreTheOnesOfTheWholeTurn(
        double yaw, double pitch, double roll, double angle, String x, String y, String z)
    {
        // 1. Arrange
        EnvironmentHistory history = withSource(
            "{'yaw':" + yaw + ",'pitch':" + pitch + ",'roll':" + roll + "}");
        Matrix4x4d expected = new Matrix4x4d()
            .axisRotation(Math.toRadians(angle), Double.parseDouble(x), Double.parseDouble(y), Double.parseDouble(z))
            .multiply(matrixOf(new Orientation(yaw, pitch, roll)));

        // Action
        Orientation turned = turnSource(history, angle, x, y, z);

        // Assert
        for ( Vector3Dd side : new Vector3Dd[] {new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)} ) {
            assertThat(matrixOf(turned).multiply(side).subtract(expected.multiply(side)).length())
                .as(turned.toString()).isLessThan(1.0e-6);
        }
    }

    @Test
    void given_aHead_when_itLooksUp_then_itsEarsGoAroundIt()
    {
        // 1. Arrange
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'head_add','position':{'x':1,'y':2,'z':1.6}}");

        // Action
        Fixtures.execute(history, "{'command':'element_turn','element':'set-1','angle':90" +
            AXIS.formatted("1", "0", "0"));

        // Assert
        Microphone left = history.getEnvironment().find("microphone-2", Microphone.class).orElseThrow();
        Microphone right = history.getEnvironment().find("microphone-3", Microphone.class).orElseThrow();
        assertPlace(left.position(), 1.0, 2.0, 1.6875);
        assertPlace(right.position(), 1.0, 2.0, 1.5125);
        assertThat(left.orientation().pitch()).isEqualTo(90.0);
        assertThat(history.getEnvironment().find("set-1", MicrophoneSet.class).orElseThrow().head().orientation())
            .isEqualTo(new Orientation(0.0, 0.0, 90.0));
    }

    @Test
    void given_aLampOrAnAxisWithoutDirection_when_turned_then_isRefused()
    {
        EnvironmentHistory history = withSource("{'yaw':0,'pitch':0,'roll':0}");
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        Fixtures.execute(history, "{'command':'light_add','kind':'lamp','position':{'x':2,'y':2,'z':1}}");

        InvalidCommandException noDirection = catchThrowableOfType(InvalidCommandException.class,
            () -> turnSource(history, 10.0, "0", "0", "0"));
        InvalidCommandException wrongKind = catchThrowableOfType(InvalidCommandException.class,
            () -> Fixtures.execute(history, "{'command':'element_turn','element':'light-3','angle':10" +
                AXIS.formatted("1", "0", "0")));

        assertThat(noDirection.getRule()).isEqualTo(Rule.OUT_OF_RANGE);
        assertThat(wrongKind.getRule()).isEqualTo(Rule.WRONG_KIND);
    }

    @ParameterizedTest
    @ValueSource(strings = {"", "/etc/passwd", "../a.wav", "a/../b.wav", ".hidden.wav", "a//b.wav", "a/", "a/.b.wav",
        "\u4e00.wav", "a\\u0000.wav"})
    void given_aPathOutOfTheFolder_when_givenToASource_then_isRefused(String path) throws IOException
    {
        EnvironmentHistory history = withSource("{'yaw':0,'pitch':0,'roll':0}");

        InvalidCommandException refusal = catchThrowableOfType(InvalidCommandException.class,
            () -> Fixtures.execute(history,
                "{'command':'source_set_sound','element':'source-1','sound':'" + path + "'}"));

        assertThat(refusal.getRule()).isEqualTo(Rule.MALFORMED);
        assertThat(new SoundFolder(folder).findSize(path)).isEmpty();
    }

    @Test
    void given_namesOfAnyCharacterSet_when_looked_then_areFoundByTheirBytes() throws IOException
    {
        // 1. Arrange
        Path other = Files.createDirectories(folder.resolve("other"));
        Path root = Files.createDirectories(folder.resolve("sounds/with space"));
        Files.writeString(Path.of(URI.create("file://" + root.toUri().getRawPath() + "P%C8RREO%208%23+%25.wav")), "12");
        Files.writeString(root.resolve("\u00f1u.wav"), "123");
        Files.writeString(other.resolve("out.wav"), "1");
        Files.createSymbolicLink(root.resolve("link.wav"), other.resolve("out.wav"));
        SoundFolder sounds = new SoundFolder(folder.resolve("sounds"));

        // Assert
        assertThat(sounds.findSize("with space/P\u00c8RREO 8#+%.wav")).hasValue(2);
        assertThat(sounds.findSize("with space/\u00c3\u00b1u.wav")).hasValue(3);
        assertThat(sounds.findSize("with space")).isEmpty();
        assertThat(sounds.findSize("with space/link.wav")).isEmpty();
        assertThat(new SoundFolder(folder.resolve("nothing")).findSize("a.wav")).isEmpty();
    }
}
