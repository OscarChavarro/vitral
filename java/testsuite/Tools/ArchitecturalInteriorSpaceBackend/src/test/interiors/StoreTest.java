package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.catchThrowableOfType;

import interiors.commands.Command;
import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import interiors.model.Environment;
import interiors.store.EnvironmentChange;
import interiors.store.EnvironmentEntry;
import interiors.store.EnvironmentState;
import interiors.store.EnvironmentStore;
import interiors.store.StaleRevisionException;
import interiors.store.StoreException;
import interiors.store.StoreException.Reason;
import interiors.store.Workspace;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.TimeUnit;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.NullSource;
import org.junit.jupiter.params.provider.ValueSource;

class StoreTest
{
    private static final Command ROOM =
        Fixtures.command("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");

    @TempDir
    private Path folder;
    private EnvironmentStore store;
    private Workspace workspace;
    private final List<EnvironmentChange> changes = new ArrayList<>();

    @BeforeEach
    void open()
    {
        store = new EnvironmentStore(folder.resolve("environments"));
        workspace = new Workspace(store, changes::add);
    }

    private Path description(String name)
    {
        return folder.resolve("environments").resolve(name).resolve("environment.json");
    }

    private static Reason reasonOf(org.assertj.core.api.ThrowableAssert.ThrowingCallable work)
    {
        StoreException problem = catchThrowableOfType(StoreException.class, work);
        assertThat(problem).isNotNull();
        return problem.getReason();
    }

    @ParameterizedTest
    @NullSource
    @ValueSource(strings = {"", ".", "..", "../other", "a/b", "a\\b", "/tmp", ".hidden", "a b", "a\n", "a\0", "ñ"})
    void given_aNameThatIsNotAWord_when_used_then_isRefusedAndNothingIsMade(String name) throws IOException
    {
        assertThat(reasonOf(() -> workspace.create(name))).isEqualTo(Reason.WRONG_NAME);
        assertThat(reasonOf(() -> workspace.getState(name))).isEqualTo(Reason.WRONG_NAME);

        try ( var files = Files.walk(folder) ) {
            assertThat(files).containsExactlyInAnyOrder(folder, folder.resolve("environments"));
        }
    }

    @Test
    void given_environments_when_listed_then_onlyTheirFoldersAreSeen() throws IOException
    {
        workspace.create("rooms");
        workspace.create("Box_2");
        Files.createDirectory(folder.resolve("environments/empty"));
        Files.writeString(folder.resolve("environments/note.txt"), "text");

        assertThat(workspace.list()).extracting(EnvironmentEntry::name).containsExactly("Box_2", "rooms");
        assertThat(reasonOf(() -> workspace.create("rooms"))).isEqualTo(Reason.ALREADY_EXISTS);
        assertThat(reasonOf(() -> workspace.getState("empty"))).isEqualTo(Reason.UNKNOWN);
    }

    @Test
    void given_acceptedCommands_when_openedAgain_then_areThereWithoutTheirUndo()
    {
        // 1. Arrange
        long first = workspace.create("rooms").revision();
        long second = workspace.execute("rooms", first, ROOM).result().revision();
        workspace.undo("rooms", second);
        long last = workspace.redo("rooms", second + 1).result().revision();
        Environment edited = workspace.getState("rooms").environment();

        // Action
        EnvironmentState opened = new Workspace(store, change -> { }).getState("rooms");

        // Assert
        assertThat(opened.environment()).isEqualTo(edited);
        assertThat(opened.canUndo()).isFalse();
        assertThat(last).isEqualTo(first + 3);
        assertThat(changes).extracting(change -> change.result().revision())
            .containsExactly(first + 1, first + 2, first + 3);
    }

    @Test
    void given_anOldRevision_when_edited_then_isRefusedAndNothingChanges() throws IOException
    {
        long first = workspace.create("rooms").revision();
        workspace.execute("rooms", first, ROOM);
        String saved = Files.readString(description("rooms"));

        for ( Runnable edit : List.<Runnable>of(
            () -> workspace.execute("rooms", first, ROOM), () -> workspace.undo("rooms", first),
            () -> workspace.redo("rooms", first), () -> workspace.check("rooms", first, ROOM)) ) {
            StaleRevisionException refusal = catchThrowableOfType(StaleRevisionException.class, edit::run);
            assertThat(refusal.getRevision()).isEqualTo(first + 1);
        }

        assertThat(Files.readString(description("rooms"))).isEqualTo(saved);
        assertThat(changes).hasSize(1);
    }

    @Test
    void given_aSaveThatFails_when_edited_then_theFileAndTheEnvironmentAreTheLastOnes() throws IOException
    {
        // 1. Arrange: the unfinished file cannot be made, as its name is taken by a folder
        EnvironmentState before = workspace.create("rooms");
        String saved = Files.readString(description("rooms"));
        Path obstacle = Files.createDirectory(description("rooms").resolveSibling(".environment.json.new"));

        // Action
        Reason reason = reasonOf(() -> workspace.execute("rooms", before.revision(), ROOM));

        // Assert
        assertThat(reason).isEqualTo(Reason.NOT_SAVED);
        assertThat(Files.readString(description("rooms"))).isEqualTo(saved);
        assertThat(workspace.getState("rooms")).isEqualTo(before);
        assertThat(changes).isEmpty();

        Files.delete(obstacle);
        assertThat(workspace.execute("rooms", before.revision(), ROOM).result().added()).containsExactly("room-1");
    }

    @Test
    void given_aProgramKilledWhileItSaves_when_read_then_isAWholeVersion() throws Exception
    {
        // 1. Arrange
        workspace.create("rooms");

        for ( int i = 0; i < 5; i++ ) {
            // Action: another process saves without rest, until it is killed
            Process process = new ProcessBuilder(
                Path.of(System.getProperty("java.home"), "bin", "java").toString(), "-cp",
                System.getProperty("java.class.path"), SavingProgram.class.getName(),
                folder.resolve("environments").toString()).redirectErrorStream(true).start();
            assertThat(process.getInputStream().read()).isEqualTo('s');
            TimeUnit.MILLISECONDS.sleep(40 + 13 * i);
            process.destroyForcibly().waitFor();

            // Assert
            Environment saved = store.read("rooms");
            assertThat(saved.elements().size()).isIn(0, SavingProgram.ROOM_COUNT);
        }
    }

    /** Saves one environment and another one, for ever */
    static final class SavingProgram
    {
        static final int ROOM_COUNT = 200;

        private SavingProgram()
        {
        }

        public static void main(String[] args)
        {
            EnvironmentStore store = new EnvironmentStore(Path.of(args[0]));
            EnvironmentHistory history = Fixtures.empty();
            Environment empty = history.getEnvironment();
            StringBuilder rooms = new StringBuilder("{'command':'batch','commands':[");
            for ( int i = 0; i < ROOM_COUNT; i++ ) {
                rooms.append(i == 0 ? "" : ",").append(
                    "{'command':'room_add','x':" + i * 4 + ",'y':0,'sizeX':3,'sizeY':3}");
            }
            Environment full = Fixtures.execute(history, rooms + "]}") == null ? null : history.getEnvironment();
            store.save("rooms", full);
            System.out.print("s");
            System.out.flush();
            while ( true ) {
                store.save("rooms", empty);
                store.save("rooms", full);
            }
        }
    }

    @Test
    void given_aFileChangedByAnotherProgram_when_edited_then_itsChangeIsNotLost() throws IOException
    {
        // 1. Arrange
        long first = workspace.create("rooms").revision();
        long second = workspace.execute("rooms", first, ROOM).result().revision();
        String box = Fixtures.file("box.environment.json");
        Files.writeString(description("rooms"), box);

        // Action
        StaleRevisionException refusal = catchThrowableOfType(
            StaleRevisionException.class, () -> workspace.undo("rooms", second));

        // Assert
        EnvironmentState state = workspace.getState("rooms");
        assertThat(Files.readString(description("rooms"))).isEqualTo(box);
        assertThat(state.environment()).isEqualTo(JsonFormat.readEnvironment(box));
        assertThat(state.revision()).isEqualTo(refusal.getRevision()).isGreaterThan(second);
        assertThat(changes).last().matches(EnvironmentChange::reloaded);
    }

    @Test
    void given_aDamagedOrRemovedFile_when_opened_then_isReportedAndNotTouched() throws IOException
    {
        long revision = workspace.create("rooms").revision();
        Files.writeString(description("rooms"), "{ \"name\"");

        assertThat(reasonOf(() -> workspace.execute("rooms", revision, ROOM))).isEqualTo(Reason.DAMAGED);
        assertThat(Files.readString(description("rooms"))).isEqualTo("{ \"name\"");

        Files.delete(description("rooms"));
        assertThat(reasonOf(() -> workspace.getState("rooms"))).isEqualTo(Reason.UNKNOWN);
        assertThat(workspace.create("rooms").environment().elements()).isEmpty();
    }
}
