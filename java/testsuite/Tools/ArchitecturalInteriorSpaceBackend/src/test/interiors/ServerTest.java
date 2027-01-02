package interiors;

import static org.assertj.core.api.Assertions.assertThat;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import interiors.radiosity.RenderparkProgram;
import interiors.server.BackendServer;
import interiors.store.EnvironmentStore;
import interiors.store.SoundFolder;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.net.Socket;
import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.time.Duration;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CompletableFuture;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Timeout;
import org.junit.jupiter.api.io.TempDir;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

@Timeout(30)
class ServerTest
{
    private static final ObjectMapper JSON = new ObjectMapper();
    private static final String ROOM = "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}";

    @TempDir
    private Path folder;
    @TempDir
    private Path sounds;
    private BackendServer server;
    private final HttpClient client = HttpClient.newBuilder().connectTimeout(Duration.ofSeconds(5)).build();

    private record Answer(int status, JsonNode body)
    {
    }

    @BeforeEach
    void start() throws IOException
    {
        server = new BackendServer(
            new EnvironmentStore(folder), new SoundFolder(sounds), 0, new RenderparkProgram(folder.resolve("nothing")), 60);
        server.start();
    }

    @AfterEach
    void stop()
    {
        server.close();
    }

    private HttpRequest.Builder request(String address)
    {
        return HttpRequest.newBuilder(URI.create("http://127.0.0.1:" + server.getPort() + address));
    }

    private Answer send(HttpRequest request)
    {
        try {
            HttpResponse<String> response = client.send(request, HttpResponse.BodyHandlers.ofString());
            return new Answer(response.statusCode(), JSON.readTree(response.body()));
        }
        catch ( IOException | InterruptedException e ) {
            throw new IllegalStateException(e);
        }
    }

    private Answer get(String address)
    {
        return send(request(address).build());
    }

    private HttpResponse<String> text(String address)
    {
        try {
            return client.send(request(address).build(), HttpResponse.BodyHandlers.ofString());
        }
        catch ( IOException | InterruptedException e ) {
            throw new IllegalStateException(e);
        }
    }

    private Answer post(String address, String body)
    {
        return send(request(address).header("Content-Type", "application/json")
            .POST(HttpRequest.BodyPublishers.ofString(body.replace('\'', '"'))).build());
    }

    private Answer command(long revision, String command)
    {
        return post("/environments/rooms/commands", "{'revision':" + revision + ",'command':" + command + "}");
    }

    private long create()
    {
        return post("/environments", "{'name':'rooms'}").body().get("revision").asLong();
    }

    /** Sends the text as it is, which HttpClient does not do */
    private String sendRaw(String text) throws IOException
    {
        try ( Socket socket = new Socket("127.0.0.1", server.getPort()) ) {
            socket.getOutputStream().write(text.replace("\n", "\r\n").getBytes(StandardCharsets.ISO_8859_1));
            return new BufferedReader(new InputStreamReader(
                socket.getInputStream(), StandardCharsets.ISO_8859_1)).readLine();
        }
    }

    @Test
    void given_aNewEnvironment_when_edited_then_eachAnswerSaysHowItIs()
    {
        Answer created = post("/environments", "{'name':'rooms'}");
        long revision = created.body().get("revision").asLong();
        Answer added = command(revision, ROOM);
        Answer undone = post("/environments/rooms/commands", "{'revision':" + (revision + 1) + ",'action':'undo'}");
        Answer redone = post("/environments/rooms/commands", "{'revision':" + (revision + 2) + ",'action':'redo'}");
        Answer read = get("/environments/rooms");
        Answer listed = get("/environments");

        assertThat(created.status()).isEqualTo(201);
        assertThat(created.body().get("environment").get("name").asText()).isEqualTo("rooms");
        assertThat(added.status()).isEqualTo(200);
        assertThat(added.body().get("result").get("added").get(0).asText()).isEqualTo("room-1");
        assertThat(added.body().get("canUndo").asBoolean()).isTrue();
        assertThat(undone.body().get("result").get("removed").get(0).asText()).isEqualTo("room-1");
        assertThat(undone.body().get("canRedo").asBoolean()).isTrue();
        assertThat(redone.body().get("result").get("revision").asLong()).isEqualTo(revision + 3);
        assertThat(read.body().get("revision").asLong()).isEqualTo(revision + 3);
        assertThat(read.body().get("environment").get("elements")).hasSize(1);
        assertThat(listed.body().get("environments").get(0).get("name").asText()).isEqualTo("rooms");
    }

    @Test
    void given_aCheck_when_asked_then_answersAsTheCommandWithoutDoingIt()
    {
        long revision = create();
        String start = "{'revision':" + revision + ",'command':";

        Answer valid = post("/environments/rooms/checks", start + ROOM + "}");
        Answer invalid = post("/environments/rooms/checks", start + "{'command':'element_remove','element':'room-1'}}");

        assertThat(valid.status()).isEqualTo(200);
        assertThat(valid.body().get("result").get("added").get(0).asText()).isEqualTo("room-1");
        JsonNode outline = valid.body().get("outlines").get(0);
        assertThat(outline.get("element").asText()).isEqualTo("room-1");
        assertThat(outline.get("outline")).hasSize(4);
        assertThat(outline.get("top").asDouble()).isEqualTo(2.7);
        assertThat(invalid.status()).isEqualTo(422);
        assertThat(invalid.body().get("problem").asText()).isEqualTo("unknownElement");
        assertThat(get("/environments/rooms").body().get("revision").asLong()).isEqualTo(revision);
    }

    @Test
    void given_anOldRevision_when_sent_then_isAConflictWithTheLastOne()
    {
        long revision = create();
        command(revision, ROOM);

        Answer answer = command(revision, ROOM);

        assertThat(answer.status()).isEqualTo(409);
        assertThat(answer.body().get("problem").asText()).isEqualTo("staleRevision");
        assertThat(answer.body().get("revision").asLong()).isEqualTo(revision + 1);
    }

    @Test
    void given_manyEditorsAtOnce_when_theyUseTheSameRevision_then_onlyOneIsAccepted()
    {
        long revision = create();

        List<CompletableFuture<Answer>> answers = new ArrayList<>();
        for ( int i = 0; i < 16; i++ ) {
            answers.add(CompletableFuture.supplyAsync(() -> command(revision, ROOM)));
        }

        assertThat(answers.stream().map(CompletableFuture::join).map(Answer::status).filter(status -> status == 200))
            .hasSize(1);
        assertThat(get("/environments/rooms").body().get("revision").asLong()).isEqualTo(revision + 1);
    }

    @ParameterizedTest
    @CsvSource(delimiter = '|', quoteCharacter = '`', value = {
        "400 | wrongName | /environments | {'name':'../rooms'}",
        "400 | wrongName | /environments | {}",
        "409 | alreadyExists | /environments | {'name':'rooms'}",
        "400 | malformed | /environments | {",
        "400 | malformed | /environments | {'name':'a','path':'/tmp'}",
        "400 | malformed | /environments/rooms/commands | {'command':{'command':'element_remove','element':'room-1'}}",
        "400 | malformed | /environments/rooms/commands | {'revision':1}",
        "400 | malformed | /environments/rooms/commands | {'revision':1,'action':'explode'}",
        "400 | malformed | /environments/rooms/checks | {'revision':1,'action':'undo'}",
        "404 | unknownEnvironment | /environments/other/commands | {'revision':1,'action':'undo'}",
        "400 | wrongName | /environments/../commands | {'revision':1,'action':'undo'}",
        "404 | unknownAddress | /other | {}",
        "405 | wrongMethod | /environments/rooms | {}"})
    void given_aWrongRequest_when_sent_then_hasItsProblem(int status, String problem, String address, String body)
    {
        create();

        Answer answer = post(address, body);

        assertThat(answer.status()).isEqualTo(status);
        assertThat(answer.body().get("problem").asText()).isEqualTo(problem);
        assertThat(answer.body().get("message").asText()).isNotBlank();
    }

    @Test
    void given_aBodyOfAnotherTypeOrTooLarge_when_sent_then_isRefused()
    {
        HttpRequest form = request("/environments").header("Content-Type", "text/plain")
            .POST(HttpRequest.BodyPublishers.ofString("{\"name\":\"rooms\"}")).build();

        assertThat(send(form).status()).isEqualTo(415);
        assertThat(post("/environments", " ".repeat(4 * 1024 * 1024 + 1)).status()).isEqualTo(413);
        assertThat(get("/environments").body().get("environments")).isEmpty();
    }

    @ParameterizedTest
    @CsvSource({
        "127.0.0.1:4203, 200", "localhost:4203, 200", "LOCALHOST, 200", "other.example:4203, 403",
        "127.0.0.1.other.example, 403", "localhost:4203@other.example, 403", "0.0.0.0, 403"})
    void given_aHost_when_called_then_onlyTheNamesOfThisComputerAreAnswered(String host, int status) throws IOException
    {
        String answer = sendRaw("GET /environments HTTP/1.1\nHost: " + host + "\nConnection: close\n\n");

        assertThat(answer).startsWith("HTTP/1.1 " + status);
    }

    @ParameterizedTest
    @CsvSource({
        "http://127.0.0.1:4202, 201", "http://localhost:4202, 201", "http://other.example, 403",
        "https://localhost.other.example, 403", "null, 403", "http://192.168.1.5:4202, 403"})
    void given_aPage_when_itSendsACommand_then_onlyTheOnesOfThisComputerAreAnswered(String origin, int status)
    {
        HttpRequest request = request("/environments").header("Content-Type", "application/json")
            .header("Origin", origin).POST(HttpRequest.BodyPublishers.ofString("{\"name\":\"rooms\"}")).build();

        assertThat(send(request).status()).isEqualTo(status);
        assertThat(Files.exists(folder.resolve("rooms"))).isEqualTo(status == 201);
    }

    @ParameterizedTest
    @ValueSource(strings = {
        "/environments/../../etc", "/environments/..", "/environments/%2e%2e", "/environments/..%2f..", "//environments",
        "/environments/", "/environments/rooms/environment.json"})
    void given_anAddressThatGoesOut_when_asked_then_isRefused(String address) throws IOException
    {
        create();

        String answer = sendRaw("GET " + address + " HTTP/1.1\nHost: localhost\nConnection: close\n\n");

        assertThat(answer).matches("HTTP/1.1 40[04].*");
    }

    @Test
    void given_aListener_when_environmentsChange_then_receivesEachChangeInOrder() throws Exception
    {
        // 1. Arrange
        HttpResponse<java.io.InputStream> events =
            client.send(request("/events").build(), HttpResponse.BodyHandlers.ofInputStream());
        BufferedReader reader = new BufferedReader(new InputStreamReader(events.body(), StandardCharsets.UTF_8));
        assertThat(events.headers().firstValue("Content-Type")).hasValue("text/event-stream; charset=utf-8");
        assertThat(nextEvent(reader)).containsExactly("event: connected", "data: {}");

        // Action
        long revision = create();
        command(revision, ROOM);
        command(revision, ROOM);
        command(revision + 1, "{'command':'element_remove','element':'room-1'}");

        // Assert
        assertThat(nextEvent(reader)).containsExactly("event: created", "data: {\"name\":\"rooms\"}");
        JsonNode added = JSON.readTree(nextEvent(reader).get(1).substring("data: ".length()));
        assertThat(added.get("name").asText()).isEqualTo("rooms");
        assertThat(added.get("result").get("added").get(0).asText()).isEqualTo("room-1");
        JsonNode removed = JSON.readTree(nextEvent(reader).get(1).substring("data: ".length()));
        assertThat(removed.get("result").get("revision").asLong()).isEqualTo(revision + 2);

        server.close();
        assertThat(isEnded(reader)).isTrue();
    }

    /** The server can end the answer, or only the connection */
    private static boolean isEnded(BufferedReader reader)
    {
        try {
            // A mesh can be announced while it is closed
            while ( reader.readLine() != null ) {
            }
            return true;
        }
        catch ( IOException e ) {
            return true;
        }
    }

    /** Without the ones of the meshes, that come when they are ready */
    private static List<String> nextEvent(BufferedReader reader) throws IOException
    {
        List<String> lines = nextEventOfAny(reader);
        while ( lines.get(0).startsWith("event: mesh") ) {
            lines = nextEventOfAny(reader);
        }
        return lines;
    }

    private static List<String> nextEventOfAny(BufferedReader reader) throws IOException
    {
        List<String> lines = new ArrayList<>();
        for ( String line = reader.readLine(); !line.isEmpty(); line = reader.readLine() ) {
            lines.add(line);
        }
        return lines;
    }

    @Test
    void given_rooms_when_theirMeshIsAsked_then_eachSurfaceHasItsNameAndItsMaterial()
    {
        long revision = create();
        Answer empty = get("/environments/rooms/meshes");
        command(revision, ROOM);

        Answer answer = get("/environments/rooms/meshes");

        assertThat(empty.status()).isEqualTo(200);
        assertThat(empty.body().get("surfaces")).isEmpty();
        assertThat(answer.body().get("revision").asLong()).isEqualTo(revision + 1);
        // 8 corners inside and 8 outside
        assertThat(answer.body().get("points")).hasSize(3 * 16);
        assertThat(answer.body().get("surfaces")).hasSize(7);
        JsonNode floor = answer.body().get("surfaces").get(1);
        assertThat(floor.get("element").asText()).isEqualTo("room-1");
        assertThat(floor.get("surface").asText()).isEqualTo("floor");
        assertThat(floor.get("material").asText()).isEqualTo("gray-carpet");
        assertThat(floor.get("patches")).hasSize(1);
        assertThat(answer.body().get("walls")).extracting(wall -> wall.get("surface").asText())
            .containsExactly("wall-1", "wall-2", "wall-3", "wall-4");
        assertThat(answer.body().get("openings")).isEmpty();
        assertThat(get("/environments/other/meshes").status()).isEqualTo(404);
    }

    @Test
    void given_aRoomThatGivesNoSolid_when_added_then_itsCommandIsUndoneAndSaid() throws Exception
    {
        // 1. Arrange
        HttpResponse<java.io.InputStream> events =
            client.send(request("/events").build(), HttpResponse.BodyHandlers.ofInputStream());
        BufferedReader reader = new BufferedReader(new InputStreamReader(events.body(), StandardCharsets.UTF_8));
        long revision = create();
        command(revision, ROOM);
        get("/environments/rooms/meshes");

        // Action: the walls of both rooms touch only along one edge
        Answer added = command(revision + 1,
            "{'command':'room_add','x':4.3,'y':4.3,'sizeX':3,'sizeY':3,'snap':false}");

        // Assert
        assertThat(added.status()).isEqualTo(200);
        List<String> event = nextEventOfAny(reader);
        while ( !event.get(0).equals("event: meshFailure") ) {
            event = nextEventOfAny(reader);
        }
        JsonNode failure = JSON.readTree(event.get(1).substring("data: ".length()));
        assertThat(failure.get("elements")).extracting(JsonNode::asText).containsExactly("room-1", "room-2");
        JsonNode undone = JSON.readTree(nextEvent(reader).get(1).substring("data: ".length()));
        assertThat(undone.get("result").get("removed").get(0).asText()).isEqualTo("room-2");
        assertThat(undone.get("canRedo").asBoolean()).isFalse();
        assertThat(get("/environments/rooms").body().get("environment").get("elements")).hasSize(1);
        assertThat(get("/environments/rooms/meshes").body().get("revision").asLong()).isEqualTo(revision + 3);
    }

    @Test
    void given_rooms_when_exported_then_theFileIsThereUntilTheyChange() throws IOException
    {
        // 1. Arrange
        long revision = create();
        Answer nothing = post("/environments/rooms/mgf", "{}");
        Answer missing = get("/environments/rooms/files/scene.mgf");
        command(revision, ROOM);
        command(revision + 1, "{'command':'light_add','kind':'ceilingPanel','position':{'x':2,'y':2,'z':0}}");

        // Action
        Answer exported = post("/environments/rooms/mgf", "{}");
        HttpResponse<String> file = text("/environments/rooms/files/scene.mgf");
        Answer listed = get("/environments");
        post("/environments/rooms/commands", "{'revision':" + (revision + 2) + ",'action':'undo'}");
        HttpResponse<String> stale = text("/environments/rooms/files/scene.mgf");
        post("/environments/rooms/commands", "{'revision':" + (revision + 3) + ",'action':'redo'}");

        // Assert
        assertThat(nothing.status()).isEqualTo(422);
        assertThat(nothing.body().get("problem").asText()).isEqualTo("noModel");
        assertThat(missing.status()).isEqualTo(404);
        assertThat(missing.body().get("problem").asText()).isEqualTo("unknownFile");
        assertThat(exported.status()).isEqualTo(200);
        assertThat(exported.body().get("content").get("lights").asInt()).isEqualTo(1);
        String hash = exported.body().get("file").get("hash").asText();
        assertThat(file.headers().firstValue("ETag")).contains("\"" + hash + "\"");
        assertThat(file.headers().firstValue("X-Is-Stale")).contains("false");
        assertThat(file.body()).contains("o room-1\n", "o light-2\n")
            .isEqualTo(Files.readString(folder.resolve("rooms/scene.mgf")));
        assertThat(listed.body().get("environments").get(0).get("files").get(0).get("isStale").asBoolean()).isFalse();
        assertThat(stale.headers().firstValue("X-Is-Stale")).contains("true");
        // The same environment has the same file, so it is right again
        assertThat(text("/environments/rooms/files/scene.mgf").headers().firstValue("X-Is-Stale")).contains("false");
        assertThat(get("/environments/rooms/files/environment.json").status()).isEqualTo(404);
        assertThat(get("/environments/other/files/scene.mgf").status()).isEqualTo(404);
        assertThat(post("/environments/other/mgf", "{}").status()).isEqualTo(404);
    }

    @Test
    void given_aRoom_when_itIsDivided_then_theCellsAreAFile_thatLightsAndSourcesDoNotMakeOld()
    {
        // 1. Arrange
        long revision = create();
        Answer nothing = post("/environments/rooms/bsp", "{}");
        command(revision, ROOM);

        // Action
        Answer divided = post("/environments/rooms/bsp", "{}");
        Answer withWalls = post("/environments/rooms/bsp", "{'walls':true,'furniture':false}");
        command(revision + 1, "{'command':'light_add','kind':'ceilingPanel','position':{'x':2,'y':2,'z':0}}");
        command(revision + 2, "{'command':'source_add','position':{'x':1,'y':1,'z':1}}");
        HttpResponse<String> current = text("/environments/rooms/files/bsp.json");
        command(revision + 3, "{'command':'element_update','element':'room-1','properties':{'height':3}}");
        HttpResponse<String> stale = text("/environments/rooms/files/bsp.json");

        // Assert
        assertThat(nothing.status()).isEqualTo(422);
        assertThat(nothing.body().get("problem").asText()).isEqualTo("noModel");
        assertThat(divided.status()).isEqualTo(200);
        assertThat(divided.body().get("content").get("leaves").asInt()).isEqualTo(7);
        assertThat(withWalls.body().get("content").get("leaves").asInt()).isEqualTo(13);
        assertThat(withWalls.body().get("milliseconds").asLong()).isGreaterThanOrEqualTo(0);
        assertThat(current.headers().firstValue("X-Is-Stale")).contains("false");
        assertThat(current.body()).contains("\"kind\":\"air\"");
        assertThat(stale.headers().firstValue("X-Is-Stale")).contains("true");
        assertThat(post("/environments/rooms/bsp", "{'wall':true}").status()).isEqualTo(400);
    }

    @Test
    void given_sourcesWithSounds_when_theirFilesAreAsked_then_saysWhichAreThere() throws IOException
    {
        // 1. Arrange
        Files.createDirectories(sounds.resolve("steps"));
        Files.writeString(sounds.resolve("steps/wood.wav"), "1234");
        long revision = create();
        command(revision, "{'command':'source_add','position':{'x':1,'y':1,'z':1},'sound':'steps/wood.wav'}");
        command(revision + 1, "{'command':'source_add','position':{'x':1,'y':1,'z':1},'sound':'steps/lost.wav'}");
        command(revision + 2, "{'command':'source_add','position':{'x':1,'y':1,'z':1}}");

        // Action
        JsonNode found = get("/environments/rooms/sounds").body().get("sounds");

        // Assert
        assertThat(found).hasSize(2);
        assertThat(found.get(0).get("element").asText()).isEqualTo("source-1");
        assertThat(found.get(0).get("isFound").asBoolean()).isTrue();
        assertThat(found.get(0).get("size").asLong()).isEqualTo(4);
        assertThat(found.get(1).get("sound").asText()).isEqualTo("steps/lost.wav");
        assertThat(found.get(1).get("isFound").asBoolean()).isFalse();
        assertThat(found.get(1).has("size")).isFalse();
        assertThat(get("/environments/rooms").body().get("environment").get("elements")).hasSize(3);
        assertThat(get("/environments/other/sounds").status()).isEqualTo(404);
    }

    @Test
    void given_aDamagedDescription_when_itsFilesAreListed_then_areStale() throws IOException
    {
        command(create(), ROOM);
        post("/environments/rooms/mgf", "{}");

        Files.writeString(folder.resolve("rooms/environment.json"), "{");

        Answer listed = get("/environments");
        assertThat(listed.status()).isEqualTo(200);
        assertThat(listed.body().get("environments").get(0).get("files").get(0).get("isStale").asBoolean()).isTrue();
    }

    @Test
    void given_aDamagedManifestOrFile_when_listed_then_isStaleAndCanBeMadeAgain() throws IOException
    {
        command(create(), ROOM);
        post("/environments/rooms/mgf", "{}");

        for ( String damaged : List.of("manifest.json", "scene.mgf") ) {
            Files.writeString(folder.resolve("rooms").resolve(damaged), "{\"files\":{\"scene.mgf\":{}}}");
            assertThat(text("/environments/rooms/files/scene.mgf").headers().firstValue("X-Is-Stale"))
                .as(damaged).contains("true");
            assertThat(post("/environments/rooms/mgf", "{}").body().get("file").get("isStale").asBoolean())
                .as(damaged).isFalse();
        }
    }

    @Test
    void given_aLight_when_theMeshIsAsked_then_hasItsBoxWithoutMaterial()
    {
        long revision = create();
        command(revision, ROOM);
        command(revision + 1, "{'command':'light_add','kind':'lamp','position':{'x':2,'y':2,'z':2}}");

        JsonNode surfaces = get("/environments/rooms/meshes").body().get("surfaces");
        Answer checked = post("/environments/rooms/checks", "{'revision':" + (revision + 2) +
            ",'command':{'command':'light_add','kind':'lamp','position':{'x':1,'y':1,'z':2}}}");

        assertThat(surfaces).hasSize(7 + 3);
        assertThat(surfaces.get(7).get("element").asText()).isEqualTo("light-2");
        assertThat(surfaces.get(7).get("surface").asText()).isEqualTo("emission");
        assertThat(surfaces.get(7).has("material")).isFalse();
        assertThat(checked.body().get("outlines").get(0).get("outline")).hasSize(4);
        assertThat(checked.body().get("outlines").get(0).get("bottom").asDouble()).isEqualTo(2.0);
    }

    @Test
    void given_theCatalog_when_asked_then_hasTheModelOfEachKind()
    {
        long revision = create();
        command(revision, ROOM);

        JsonNode pieces = get("/catalog").body().get("furniture");
        Answer checked = post("/environments/rooms/checks", "{'revision':" + (revision + 1) +
            ",'command':{'command':'furniture_add','kind':'desk','position':{'x':2,'y':2,'z':0}}}");
        command(revision + 1, "{'command':'furniture_add','kind':'desk','position':{'x':2,'y':2,'z':0}}");
        JsonNode surfaces = get("/environments/rooms/meshes").body().get("surfaces");

        assertThat(pieces).isNotEmpty().allMatch(piece -> !piece.get("faces").isEmpty() &&
            piece.get("slots").get(0).get("reflectance").has("red"));
        assertThat(checked.body().get("outlines").size()).isGreaterThan(1);
        assertThat(checked.body().get("outlines").get(0).get("element").asText()).isEqualTo("furniture-2");
        assertThat(surfaces).filteredOn(surface -> surface.path("element").asText().equals("furniture-2"))
            .isNotEmpty().allMatch(surface -> surface.has("material"));
    }
}
