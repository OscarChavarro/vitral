package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

import com.fasterxml.jackson.annotation.JsonSubTypes;
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import interiors.commands.Command;
import interiors.radiosity.RenderparkProgram;
import interiors.server.BackendServer;
import interiors.store.EnvironmentStore;
import interiors.store.SoundFolder;
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Base64;
import java.util.List;
import javax.imageio.ImageIO;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Timeout;
import org.junit.jupiter.api.io.TempDir;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

@Timeout(60)
class McpTest
{
    private static final ObjectMapper JSON = new ObjectMapper();
    private static final String MODERN = "2026-07-28";
    private static final String META = "'_meta':{'io.modelcontextprotocol/protocolVersion':'" + MODERN +
        "','io.modelcontextprotocol/clientCapabilities':{}}";

    @TempDir
    private Path folder;
    @TempDir
    private Path sounds;
    private BackendServer server;
    private final HttpClient client = HttpClient.newHttpClient();

    private record Answer(int status, JsonNode body)
    {
    }

    /** @param content what the tool says, already read */
    private record Result(boolean isError, JsonNode content, JsonNode raw)
    {
        long revision()
        {
            return content.get("revision").asLong();
        }
    }

    @BeforeEach
    void start() throws IOException
    {
        server = new BackendServer(new EnvironmentStore(folder), new SoundFolder(sounds), 0,
            new RenderparkProgram(folder.resolve("nothing")), 60);
        server.start();
    }

    @AfterEach
    void stop()
    {
        server.close();
    }

    private Answer post(String body, String... headers)
    {
        HttpRequest.Builder request = HttpRequest.newBuilder(URI.create("http://127.0.0.1:" + server.getPort() + "/mcp"))
            .header("Content-Type", "application/json").header("Accept", "application/json, text/event-stream")
            .POST(HttpRequest.BodyPublishers.ofString(body.replace('\'', '"')));
        if ( headers.length > 0 ) {
            request.headers(headers);
        }
        try {
            HttpResponse<String> response = client.send(request.build(), HttpResponse.BodyHandlers.ofString());
            return new Answer(response.statusCode(),
                response.body().isEmpty() ? null : JSON.readTree(response.body()));
        }
        catch ( IOException | InterruptedException e ) {
            throw new IllegalStateException(e);
        }
    }

    private Answer modern(String method, String params, String... more)
    {
        List<String> headers = new ArrayList<>(List.of("MCP-Protocol-Version", MODERN, "Mcp-Method", method));
        headers.addAll(List.of(more));
        return post("{'jsonrpc':'2.0','id':1,'method':'" + method + "','params':{" + params + META + "}}",
            headers.toArray(String[]::new));
    }

    private Result call(String tool, String arguments)
    {
        JsonNode result = modern("tools/call", "'name':'" + tool + "','arguments':" + arguments + ",", "Mcp-Name", tool)
            .body().get("result");
        try {
            return new Result(result.get("isError").asBoolean(),
                JSON.readTree(result.get("content").get(0).get("text").asText()), result);
        }
        catch ( IOException e ) {
            throw new IllegalStateException(e);
        }
    }

    private long create()
    {
        return call("environment_create", "{'environment':'rooms'}").revision();
    }

    private Result edit(String tool, long revision, String arguments)
    {
        return call(tool, "{'environment':'rooms','revision':" + revision + "," + arguments + "}");
    }

    @Test
    void given_aModernClient_when_itDiscoversAndLists_then_theAnswersHaveWhatTheProtocolSays()
    {
        JsonNode discovered = modern("server/discover", "").body().get("result");
        JsonNode listed = modern("tools/list", "").body().get("result");

        assertThat(discovered.get("supportedVersions").get(0).asText()).isEqualTo(MODERN);
        assertThat(discovered.get("capabilities").has("tools")).isTrue();
        assertThat(discovered.get("instructions").asText()).contains("revision");
        for ( JsonNode result : List.of(discovered, listed) ) {
            assertThat(result.get("resultType").asText()).isEqualTo("complete");
            assertThat(result.get("ttlMs").asInt()).isPositive();
            assertThat(result.get("cacheScope").asText()).isEqualTo("private");
            assertThat(result.get("_meta").get("io.modelcontextprotocol/serverInfo").has("version")).isTrue();
        }
    }

    @Test
    void given_allTheCommands_when_listed_then_eachOneIsATool_andAllTheArgumentsAreDescribed()
    {
        JsonNode tools = modern("tools/list", "").body().get("result").get("tools");

        List<String> names = new ArrayList<>();
        tools.forEach(tool -> names.add(tool.get("name").asText()));
        assertThat(names).doesNotHaveDuplicates().containsAll(
            Arrays.stream(Command.class.getAnnotation(JsonSubTypes.class).value())
                .map(JsonSubTypes.Type::name).toList());
        for ( JsonNode tool : tools ) {
            JsonNode schema = tool.get("inputSchema");
            assertThat(schema.get("type").asText()).isEqualTo("object");
            schema.get("properties").forEach(
                property -> assertThat(property.get("description").asText()).isNotBlank());
            schema.path("required").forEach(
                name -> assertThat(schema.get("properties").has(name.asText())).isTrue());
        }
        JsonNode opening = find(tools, "opening_add").get("inputSchema");
        assertThat(opening.get("required").toString()).isEqualTo(
            "[\"revision\",\"environment\",\"distance\",\"kind\",\"host\"]");
        assertThat(opening.get("properties").get("kind").get("enum").toString())
            .isEqualTo("[\"door\",\"window\",\"passage\"]");
        assertThat(find(tools, "corridor_add").get("inputSchema").get("properties").get("axis").get("items")
            .get("required").toString()).isEqualTo("[\"x\",\"y\"]");
    }

    private static JsonNode find(JsonNode tools, String name)
    {
        for ( JsonNode tool : tools ) {
            if ( tool.get("name").asText().equals(name) ) {
                return tool;
            }
        }
        throw new AssertionError(name);
    }

    @ParameterizedTest
    @CsvSource(delimiter = '|', value = {
        "tools/list | tools/call | 2026-07-28 | 400 | -32020",
        "tools/list | tools/list | 2025-11-25 | 400 | -32020",
        "ping       | ping       | 2026-07-28 | 404 | -32601",
        "nothing    | nothing    | 2026-07-28 | 404 | -32601",
        "initialize | initialize | 2026-07-28 | 404 | -32601"
    })
    void given_aWrongModernRequest_when_sent_then_theProblemIsTheOneOfTheProtocol(
        String method, String methodHeader, String versionHeader, int status, int code)
    {
        Answer answer = post("{'jsonrpc':'2.0','id':'a','method':'" + method + "','params':{" + META + "}}",
            "MCP-Protocol-Version", versionHeader, "Mcp-Method", methodHeader);

        assertThat(answer.status()).isEqualTo(status);
        assertThat(answer.body().get("error").get("code").asInt()).isEqualTo(code);
        assertThat(answer.body().get("id").asText()).isEqualTo("a");
    }

    @Test
    void given_otherMistakes_when_sent_then_eachOneHasItsCode()
    {
        Answer future = post("{'jsonrpc':'2.0','id':1,'method':'tools/list','params':{'_meta':{" +
            "'io.modelcontextprotocol/protocolVersion':'2099-01-01'}}}", "MCP-Protocol-Version", "2099-01-01");
        Answer withoutMeta = post("{'jsonrpc':'2.0','id':1,'method':'tools/list'}", "MCP-Protocol-Version", MODERN);
        Answer withoutName = modern("tools/call", "'name':'environment_list',");
        Answer encodedName = modern("tools/call", "'name':'environment_list',", "Mcp-Name",
            "=?base64?" + Base64.getEncoder().encodeToString("environment_list".getBytes()) + "?=");
        Answer unknownTool = modern("tools/call", "'name':'nothing',", "Mcp-Name", "nothing");

        assertThat(future.status()).isEqualTo(400);
        assertThat(future.body().get("error").get("code").asInt()).isEqualTo(-32022);
        assertThat(future.body().get("error").get("data").get("supported").get(0).asText()).isEqualTo(MODERN);
        assertThat(withoutMeta.status()).isEqualTo(400);
        assertThat(withoutMeta.body().get("error").get("code").asInt()).isEqualTo(-32602);
        assertThat(withoutName.body().get("error").get("code").asInt()).isEqualTo(-32020);
        assertThat(encodedName.body().has("result")).isTrue();
        assertThat(unknownTool.body().get("error").get("code").asInt()).isEqualTo(-32602);
        assertThat(post("{").body().get("error").get("code").asInt()).isEqualTo(-32700);
        assertThat(post("[]").body().get("error").get("code").asInt()).isEqualTo(-32600);
    }

    @Test
    void given_aLegacyClient_when_itBegins_then_itGetsItsVersion_andUsesTheSameTools()
    {
        Answer begun = post("{'jsonrpc':'2.0','id':0,'method':'initialize','params':{'protocolVersion':'2025-06-18'," +
            "'capabilities':{},'clientInfo':{'name':'test','version':'1'}}}");
        Answer notified = post("{'jsonrpc':'2.0','method':'notifications/initialized'}",
            "MCP-Protocol-Version", "2025-06-18");
        Answer listed = post("{'jsonrpc':'2.0','id':1,'method':'tools/list'}", "MCP-Protocol-Version", "2025-06-18");
        Answer called = post("{'jsonrpc':'2.0','id':2,'method':'tools/call','params':{'name':'environment_list'}}",
            "MCP-Protocol-Version", "2025-06-18");
        Answer newer = post("{'jsonrpc':'2.0','id':0,'method':'initialize','params':{'protocolVersion':'2099-01-01'}}");

        assertThat(begun.body().get("result").get("protocolVersion").asText()).isEqualTo("2025-06-18");
        assertThat(begun.body().get("result").has("resultType")).isFalse();
        assertThat(notified.status()).isEqualTo(202);
        assertThat(notified.body()).isNull();
        assertThat(listed.body().get("result").get("tools")).isNotEmpty();
        assertThat(called.body().get("result").get("content").get(0).get("text").asText()).isEqualTo("[]");
        assertThat(newer.body().get("result").get("protocolVersion").asText()).isEqualTo("2025-11-25");
        assertThat(post("{'jsonrpc':'2.0','id':3,'method':'ping'}").body().get("result")).isEmpty();
    }

    @Test
    void given_aPageOfAnotherSite_when_itCalls_then_itIsRefused()
    {
        assertThat(post("{'jsonrpc':'2.0','id':1,'method':'tools/list'}", "Origin", "http://example.com").status())
            .isEqualTo(403);
    }

    @Test
    void given_theRoomsModel_when_madeWithABatch_then_itHasThePolygonsOfThePaper()
    {
        Result made = edit("batch", create(), "'commands':[" +
            "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':5}," +
            "{'command':'room_add','x':4.1,'y':0,'sizeX':5,'sizeY':5}," +
            "{'command':'opening_add','kind':'door','host':'room-1','surface':'wall-2','distance':2}]");
        JsonNode report = call("environment_validate", "{'environment':'rooms'}").content().get("report");

        assertThat(made.isError()).isFalse();
        assertThat(made.content().get("added").toString()).isEqualTo("[\"room-1\",\"room-2\",\"opening-3\"]");
        assertThat(report.get("rooms").asInt()).isEqualTo(2);
        assertThat(report.get("corridors").asInt()).isZero();
        assertThat(report.get("polygons").asInt()).isEqualTo(20);
        assertThat(report.get("connections").get(0).get("from").asText()).isEqualTo("room-1");
        assertThat(report.get("connections").get(0).get("to").asText()).isEqualTo("room-2");
        assertThat(report.get("separated")).isEmpty();
        assertThat(report.get("dark")).hasSize(2);
    }

    @Test
    void given_wrongCommands_when_called_then_theAnswerNamesTheRule_andNothingChanges()
    {
        long revision = create();
        long next = edit("room_add", revision, "'x':0,'y':0,'sizeX':4,'sizeY':4").revision();
        Result stale = edit("room_add", revision, "'x':9,'y':0,'sizeX':4,'sizeY':4");
        Result outside = edit("opening_add", next, "'kind':'door','host':'room-1','surface':'wall-1','distance':3.5");
        Result unknown = edit("room_add", next, "'x':9,'y':0,'sizeX':4,'sizeY':4,'color':1");
        Result missing = call("room_add", "{'x':9,'y':0,'sizeX':4,'sizeY':4}");
        Result described = call("environment_describe", "{'environment':'rooms','kind':'room'}");

        assertThat(stale.isError()).isTrue();
        assertThat(stale.content().get("problem").asText()).isEqualTo("staleRevision");
        assertThat(stale.revision()).isEqualTo(next);
        assertThat(outside.content().get("problem").asText()).isEqualTo("openingOutsideWall");
        assertThat(outside.content().get("elements").toString()).contains("room-1");
        assertThat(unknown.content().get("problem").asText()).isEqualTo("malformed");
        assertThat(missing.content().get("problem").asText()).isEqualTo("malformed");
        assertThat(described.content().get("elements")).hasSize(1);
    }

    @Test
    void given_aBatchWithAMistake_when_called_then_theMessageSaysWhichCommandItIs()
    {
        long revision = create();
        String room = "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}";
        Result unknown = edit("batch", revision, "'commands':[" + room +
            ",{'command':'element_remove','element':'room-7'}]");
        Result tooHigh = edit("batch", revision, "'commands':[" + room +
            ",{'command':'light_add','kind':'lamp','position':{'x':2,'y':2,'z':9}}]");

        assertThat(unknown.content().get("message").asText()).endsWith("(command 2 of the batch)");
        assertThat(tooHigh.content().get("message").asText())
            .endsWith("(light-2 is of the command 2 of the batch)");
    }

    @Test
    void given_aSolidThatCannotBeMade_when_itsCommandEnds_then_itIsAlreadyUndone()
    {
        long revision = edit("room_add", create(), "'x':0,'y':0,'sizeX':4,'sizeY':4").revision();
        // Both walls touch only along an edge
        Result refused = edit("room_add", revision, "'x':4.3,'y':4.3,'sizeX':4,'sizeY':4,'snap':false");
        Result repeated = edit("room_add", refused.revision(), "'x':8,'y':8,'sizeX':4,'sizeY':4");

        assertThat(refused.isError()).isTrue();
        assertThat(refused.content().get("problem").asText()).isEqualTo("meshFailure");
        assertThat(refused.content().get("message").asText()).endsWith("The command was undone");
        assertThat(repeated.isError()).isFalse();
    }

    @Test
    void given_aFurnishedRoom_when_undoneAndRedone_then_theToolsTellIt()
    {
        long revision = edit("batch", create(), "'commands':[" +
            "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}," +
            "{'command':'light_add','kind':'ceilingPanel','position':{'x':2,'y':2,'z':0}}]").revision();
        Result undone = call("undo", "{'environment':'rooms','revision':" + revision + "}");
        Result redone = call("redo", "{'environment':'rooms','revision':" + undone.revision() + "}");
        Result surfaces = call("surface_list", "{'environment':'rooms','element':'room-1'}");

        assertThat(undone.content().get("removed")).hasSize(2);
        assertThat(redone.content().get("added")).hasSize(2);
        JsonNode wall = surfaces.content().get("surfaces").get(3);
        assertThat(wall.get("surface").asText()).isEqualTo("wall-2");
        assertThat(wall.get("length").asDouble()).isEqualTo(4.0);
        assertThat(wall.get("start").get("x").asDouble()).isEqualTo(4.0);
        assertThat(call("material_list", "{'environment':'rooms'}").content().get("defaults").get("floor").asText())
            .isEqualTo("gray-carpet");
        assertThat(call("catalog_list", "{}").content()).isNotEmpty();
    }

    @Test
    void given_aFolderOfSounds_when_listed_then_itsPathsAreTheOnesOfTheSources() throws IOException
    {
        Files.createDirectories(sounds.resolve("música/old"));
        Files.write(sounds.resolve("música/old/Piano 1+2.WAV"), new byte[7]);
        Files.write(sounds.resolve("música/notes.txt"), new byte[7]);
        Files.write(sounds.resolve(".hidden.wav"), new byte[7]);
        Files.createSymbolicLink(sounds.resolve("loop"), sounds);

        JsonNode top = call("sound_list", "{}").content();
        String inner = top.get("folders").get(0).asText();
        JsonNode found = call("sound_list", "{'text':'piano'}").content().get("sounds");
        String path = found.get(0).get("sound").asText();
        edit("source_add", create(), "'position':{'x':1,'y':1,'z':1.5},'sound':'" + path + "'");

        assertThat(top.get("folders")).hasSize(1);
        assertThat(top.get("sounds")).isEmpty();
        assertThat(call("sound_list", "{'folder':'" + inner + "'}").content().get("folders")).hasSize(1);
        assertThat(found).hasSize(1);
        assertThat(found.get(0).get("name").asText()).isEqualTo("música/old/Piano 1+2.WAV");
        assertThat(new SoundFolder(sounds).findSize(path)).hasValue(7);
        assertThat(call("sound_list", "{'folder':'../'}").isError()).isTrue();
    }

    @Test
    void given_aBuilding_when_seen_then_thePlanIsAnImage_andTheLightNeedsItsProgram() throws IOException
    {
        long revision = create();
        Result nothing = call("view_plan", "{'environment':'rooms'}");
        edit("room_add", revision, "'x':0,'y':0,'sizeX':8,'sizeY':4");
        Result plan = call("view_plan", "{'environment':'rooms','size':600}");
        JsonNode image = plan.raw().get("content").get(1);
        var pixels = ImageIO.read(new ByteArrayInputStream(Base64.getDecoder().decode(image.get("data").asText())));

        assertThat(nothing.isError()).isTrue();
        assertThat(image.get("mimeType").asText()).isEqualTo("image/png");
        assertThat(pixels.getWidth()).isBetween(595, 601);
        assertThat(pixels.getHeight()).isBetween(330, 360);
        assertThat(call("view_image", "{'environment':'rooms'}").content().get("problem").asText())
            .isEqualTo("noSolver");
        assertThat(call("radiosity_start", "{'environment':'rooms'}").content().get("problem").asText())
            .isEqualTo("noSolver");
        assertThat(call("mgf_export", "{'environment':'rooms'}").content().get("content").get("faces").asInt())
            .isPositive();
        assertThat(call("radiosity_status", "{'job':'radiosity-9'}").isError()).isTrue();
    }

    @Test
    void given_aRoomWithASource_when_divided_then_eachCellCanBeAsked()
    {
        long revision = create();
        edit("room_add", revision, "'x':0,'y':0,'sizeX':5,'sizeY':5");
        edit("source_add", revision + 1, "'position':{'x':1,'y':1,'z':1.5}");
        Result early = call("bsp_describe", "{'environment':'rooms'}");

        Result made = call("bsp_build", "{'environment':'rooms'}");
        JsonNode all = call("bsp_describe", "{'environment':'rooms'}").content();
        int leaf = all.get("places").get(0).get("leaf").asInt();
        JsonNode cell = call("bsp_describe", "{'environment':'rooms','point':{'x':4,'y':4,'z':1}}").content();
        edit("room_add", revision + 2, "'x':9,'y':0,'sizeX':5,'sizeY':5");

        assertThat(early.isError()).isTrue();
        assertThat(made.content().get("content").get("cells").get("air").asInt()).isEqualTo(1);
        assertThat(all.get("content").get("leaves").asInt()).isEqualTo(7);
        assertThat(all.get("places").get(0).get("kind").asText()).isEqualTo("air");
        assertThat(cell.get("cell").get("leaf").asInt()).isEqualTo(leaf);
        assertThat(cell.get("cell").get("volume").asDouble()).isCloseTo(5 * 5 * 2.7, within(1.0e-3));
        assertThat(cell.get("cell").get("walls")).hasSize(6);
        assertThat(cell.get("file").get("isStale").asBoolean()).isFalse();
        assertThat(call("bsp_describe", "{'environment':'rooms','leaf':7}").isError()).isTrue();
        assertThat(call("bsp_describe", "{'environment':'rooms','leaf':0}").content().get("file").get("isStale")
            .asBoolean()).isTrue();
    }
}
