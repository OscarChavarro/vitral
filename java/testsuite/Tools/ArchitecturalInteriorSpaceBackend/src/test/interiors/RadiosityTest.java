package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import interiors.radiosity.RenderparkProgram;
import interiors.server.BackendServer;
import interiors.store.EnvironmentStore;
import interiors.store.SoundFolder;
import java.io.IOException;
import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.attribute.PosixFilePermissions;
import java.time.Duration;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.function.Predicate;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Timeout;
import org.junit.jupiter.api.io.TempDir;

/** The calculation of the light: its requests with a program in the place of rpk, and then rpk */
@Timeout(90)
class RadiosityTest
{
    private static final ObjectMapper JSON = new ObjectMapper();
    private static final String ROOM = "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}";
    private static final String LAMP =
        "{'command':'light_add','kind':'lamp','position':{'x':2,'y':2,'z':2},'sizeX':0.5,'sizeY':0.5}";
    private static final String START = "#!/bin/bash\nfor out; do case $last in --radiance-model-output) file=$out;; " +
        "esac; last=$out; done\necho; echo 'radiance iteration 0000'\n";
    private static final String GOOD_PROGRAM = START + "echo 'radiance iteration 0001'\necho solution > \"$file\"\n";
    private static final String SLOW_PROGRAM = START + "exec sleep 60\n";

    @TempDir
    private Path folder;
    private BackendServer server;
    private final HttpClient client = HttpClient.newBuilder().connectTimeout(Duration.ofSeconds(5)).build();

    private record Answer(int status, JsonNode body)
    {
        private String problem()
        {
            return body.path("problem").asText();
        }
    }

    @AfterEach
    void stop()
    {
        if ( server != null ) {
            server.close();
        }
    }

    private void start(Path home, int timeoutSeconds) throws IOException
    {
        server = new BackendServer(new EnvironmentStore(folder.resolve("environments")),
            new SoundFolder(folder.resolve("sounds")), 0, new RenderparkProgram(home), timeoutSeconds);
        server.start();
    }

    private void startWith(String script) throws IOException
    {
        startWith(script, 60);
    }

    private void startWith(String script, int timeoutSeconds) throws IOException
    {
        Path program = new RenderparkProgram(folder).getProgram();
        Files.createDirectories(program.getParent());
        Files.writeString(program, script);
        Files.setPosixFilePermissions(program, PosixFilePermissions.fromString("rwx------"));
        start(folder, timeoutSeconds);
    }

    private Answer send(String method, String address, String body)
    {
        HttpRequest request = HttpRequest.newBuilder(URI.create("http://127.0.0.1:" + server.getPort() + address))
            .header("Content-Type", "application/json")
            .method(method, HttpRequest.BodyPublishers.ofString(body.replace('\'', '"'))).build();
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
        return send("GET", address, "");
    }

    private void build(String name, String... commands)
    {
        long revision = send("POST", "/environments", "{'name':'" + name + "'}").body().get("revision").asLong();
        for ( String command : commands ) {
            edit(name, revision, command);
            revision++;
        }
    }

    private void edit(String name, long revision, String command)
    {
        assertThat(send("POST", "/environments/" + name + "/commands",
            "{'revision':" + revision + ",'command':" + command + "}").status()).isEqualTo(200);
    }

    private Answer compute(String name, String body)
    {
        return send("POST", "/environments/" + name + "/radiosity", body);
    }

    private JsonNode waitFor(String id, Predicate<JsonNode> condition) throws InterruptedException
    {
        JsonNode job = get("/jobs/" + id).body();
        while ( !condition.test(job) ) {
            Thread.sleep(10);
            job = get("/jobs/" + id).body();
        }
        return job;
    }

    private JsonNode waitForState(String id, String state) throws InterruptedException
    {
        return waitFor(id, job -> job.get("state").asText().equals(state));
    }

    private JsonNode fileOf(String name, String file)
    {
        for ( JsonNode each : get("/environments/" + name + "/files").body().get("files") ) {
            if ( each.get("file").asText().equals(file) ) {
                return each;
            }
        }
        return null;
    }

    @Test
    void given_lights_when_computed_then_theSolutionIsOfTheEnvironmentUntilItChanges() throws Exception
    {
        startWith(GOOD_PROGRAM);
        build("rooms", ROOM, LAMP);

        Answer asked = compute("rooms", "{'quality':'final'}");
        JsonNode done = waitForState(asked.body().get("id").asText(), "done");

        assertThat(asked.status()).isEqualTo(202);
        assertThat(asked.body().get("state").asText()).isEqualTo("queued");
        assertThat(done.get("quality").asText()).isEqualTo("final");
        assertThat(done.get("device").asText()).isEqualTo("gpu");
        assertThat(done.get("iteration").asInt()).isEqualTo(2);
        assertThat(done.get("iterations").asInt()).isEqualTo(10);
        assertThat(fileOf("rooms", "radiosity.wrl").get("isStale").asBoolean()).isFalse();
        assertThat(Files.readString(folder.resolve("environments/rooms/radiosity.wrl"))).isEqualTo("solution\n");
        assertThat(Files.readString(folder.resolve("environments/rooms/radiosity.log")))
            .contains("--gpu --gpu-stages radiance", "radiance iteration 0001");

        long revision = get("/environments/rooms").body().get("revision").asLong();
        edit("rooms", revision, "{'command':'head_add','position':{'x':1,'y':1,'z':1.6}}");
        assertThat(fileOf("rooms", "radiosity.wrl").get("isStale").asBoolean()).as("with a head").isFalse();
        revision++;
        edit("rooms", revision, "{'command':'element_remove','element':'light-2'}");
        assertThat(fileOf("rooms", "radiosity.wrl").get("isStale").asBoolean()).isTrue();
        send("POST", "/environments/rooms/commands", "{'revision':" + (revision + 1) + ",'action':'undo'}");
        assertThat(fileOf("rooms", "radiosity.wrl").get("isStale").asBoolean()).isFalse();
    }

    @Test
    void given_theCpu_when_computed_then_rpkIsNotAskedForTheGpu() throws Exception
    {
        startWith(GOOD_PROGRAM);
        build("rooms", ROOM, LAMP);

        waitForState(compute("rooms", "{'device':'cpu'}").body().get("id").asText(), "done");

        assertThat(Files.readString(folder.resolve("environments/rooms/radiosity.log")))
            .contains("--iterations 6").doesNotContain("--gpu");
    }

    @Test
    void given_noLights_when_asked_then_isRefused() throws Exception
    {
        startWith(GOOD_PROGRAM);
        build("dark", ROOM);
        build("empty");

        assertThat(compute("dark", "{}").problem()).isEqualTo("noLights");
        assertThat(compute("dark", "{}").status()).isEqualTo(422);
        assertThat(compute("empty", "{}").problem()).isEqualTo("noModel");
        assertThat(compute("other", "{}").status()).isEqualTo(404);
        assertThat(get("/environments/other/files").status()).isEqualTo(404);
        assertThat(compute("dark", "{'quality':'best'}").status()).isEqualTo(400);
        assertThat(get("/jobs").body().get("jobs")).isEmpty();
        assertThat(get("/jobs/radiosity-7").problem()).isEqualTo("unknownJob");
    }

    @Test
    void given_noProgram_when_asked_then_saysIt() throws Exception
    {
        start(folder.resolve("nothing"), 60);
        build("rooms", ROOM, LAMP);

        Answer answer = compute("rooms", "{}");

        assertThat(answer.status()).isEqualTo(503);
        assertThat(answer.problem()).isEqualTo("noSolver");
    }

    @Test
    void given_aProgramThatFails_when_computed_then_theLastSolutionStays() throws Exception
    {
        startWith("#!/bin/bash\necho '--gpu: there is no usable Vulkan 1.4 device'\nexit 1\n");
        build("rooms", ROOM, LAMP);
        Files.writeString(folder.resolve("environments/rooms/radiosity.wrl"), "before");

        JsonNode failed = waitForState(compute("rooms", "{}").body().get("id").asText(), "failed");

        assertThat(failed.get("message").asText()).contains("--gpu: there is no usable Vulkan 1.4 device");
        assertThat(Files.readString(folder.resolve("environments/rooms/radiosity.wrl"))).isEqualTo("before");
    }

    @Test
    void given_aProgramWithoutResult_when_computed_then_fails() throws Exception
    {
        startWith(START);
        build("rooms", ROOM, LAMP);

        JsonNode failed = waitForState(compute("rooms", "{}").body().get("id").asText(), "failed");

        assertThat(failed.get("message").asText()).contains("without a solution");
    }

    @Test
    void given_aSlowProgram_when_canceled_then_stopsAndTheNextOneBegins() throws Exception
    {
        startWith(SLOW_PROGRAM);
        build("first", ROOM, LAMP);
        build("second", ROOM, LAMP);

        String running = compute("first", "{}").body().get("id").asText();
        waitFor(running, job -> job.get("iteration").asInt() == 1);
        String replaced = compute("second", "{}").body().get("id").asText();
        String waiting = compute("second", "{'quality':'final'}").body().get("id").asText();
        assertThat(get("/jobs/" + replaced).body().get("state").asText()).isEqualTo("canceled");
        assertThat(get("/jobs/" + waiting).body().get("state").asText()).isEqualTo("queued");

        Answer canceled = send("DELETE", "/jobs/" + running, "");

        assertThat(canceled.body().get("state").asText()).isEqualTo("canceled");
        waitForState(waiting, "running");
        assertThat(get("/jobs").body().get("jobs")).hasSize(3);
        assertThat(fileOf("first", "radiosity.wrl")).isNull();
    }

    private JsonNode seeImage(String more) throws Exception
    {
        JsonNode result = send("POST", "/mcp", "{'jsonrpc':'2.0','id':1,'method':'tools/call','params':{" +
            "'name':'view_image','arguments':{'environment':'Lit'" + more + "}}}").body().get("result");
        JsonNode content = result.get("content");
        return content.size() == 2 ? content.get(1) : JSON.readTree(content.get(0).get("text").asText());
    }

    @Test
    void given_anImageThatIsSlow_when_askedAgain_then_itIsTheSameOne() throws Exception
    {
        startWith("#!/bin/bash\nfor out; do case $last in --radiance-image-output) file=$out;; esac; last=$out; done\n" +
            "echo run >> '" + folder.resolve("runs") + "'\nsleep 1.5\necho image > \"$file\"\n");
        build("Lit", ROOM, LAMP);

        JsonNode early = seeImage(",'waitSeconds':0");
        JsonNode late = seeImage("");

        assertThat(early.get("state").asText()).isEqualTo("running");
        assertThat(late.get("data").asText()).isEqualTo("aW1hZ2UK");
        assertThat(Files.readAllLines(folder.resolve("runs"))).hasSize(1);
    }

    @Test
    void given_aProgramThatFails_when_anImageIsAsked_then_saysWhy() throws Exception
    {
        startWith("#!/bin/bash\necho 'no device'\nexit 1\n");
        build("Lit", ROOM, LAMP);

        JsonNode problem = seeImage("");

        assertThat(problem.get("problem").asText()).isEqualTo("noImage");
        assertThat(problem.get("message").asText()).contains("no device");
    }

    @Test
    void given_aSlowProgram_when_itsTimeEnds_then_isStopped() throws Exception
    {
        startWith(SLOW_PROGRAM, 1);
        build("rooms", ROOM, LAMP);

        JsonNode failed = waitForState(compute("rooms", "{}").body().get("id").asText(), "failed");

        assertThat(failed.get("message").asText()).contains("more than 1 s");
    }

    @Test
    void given_aSlowProgram_when_theBackendEnds_then_itEndsToo() throws Exception
    {
        startWith(START + "echo $$ > " + folder.resolve("pid") + "\necho 'radiance iteration 0004'\nexec sleep 60\n");
        build("rooms", ROOM, LAMP);
        waitFor(compute("rooms", "{}").body().get("id").asText(), job -> job.get("iteration").asInt() == 5);
        long pid = Long.parseLong(Files.readString(folder.resolve("pid")).strip());

        server.close();

        assertThat(ProcessHandle.of(pid).map(ProcessHandle::isAlive).orElse(false)).isFalse();
    }

    /** It needs `RPK_BIN`, the program of a folder of rpkCpp, and its libraries in `LD_LIBRARY_PATH` */
    private void startWithRenderpark() throws IOException
    {
        String program = System.getenv("RPK_BIN");
        assumeTrue(program != null && Files.isExecutable(Path.of(program)), "RPK_BIN is not a program");
        Path home = Path.of(program).toAbsolutePath();
        for ( int i = 0; i < 6; i++ ) {
            home = home.getParent();
        }
        start(home, 60);
    }

    private double[] numbersOf(String text, String start)
    {
        Matcher matcher = Pattern.compile(start + " \\[([^\\]]*)\\]").matcher(text);
        assertThat(matcher.find()).isTrue();
        return Arrays.stream(matcher.group(1).trim().split("[\\s,]+")).mapToDouble(Double::parseDouble).toArray();
    }

    @Test
    void given_coloredRooms_when_rpkComputesThem_then_hasTheSizesAndTheColorsOfTheModel() throws Exception
    {
        // 1. Arrange: three closed rooms that are gray, red and green
        startWithRenderpark();
        String[] materials = {
            "'id':'gray','name':'Gray','reflectance':{'red':0.5,'green':0.5,'blue':0.5},'acoustic':'plaster'",
            "'id':'red','name':'Red','reflectance':{'red':0.5,'green':0.1,'blue':0.1},'acoustic':'plaster'",
            "'id':'green','name':'Green','reflectance':{'red':0.1,'green':0.5,'blue':0.1},'acoustic':'plaster'"};
        List<String> commands = new ArrayList<>();
        for ( String material : materials ) {
            commands.add("{'command':'material_add'," + material + "}");
        }
        String[] names = {"gray", "red", "green"};
        for ( int i = 0; i < names.length; i++ ) {
            commands.add("{'command':'room_add','x':" + 6 * i + ",'y':0,'sizeX':4,'sizeY':4}");
        }
        for ( int i = 0; i < names.length; i++ ) {
            for ( String surface : List.of("walls", "floor", "ceiling") ) {
                commands.add("{'command':'surface_set_material','element':'room-" + (i + 1) +
                    "','surface':'" + surface + "','material':'" + names[i] + "'}");
            }
            commands.add("{'command':'light_add','kind':'lamp','position':{'x':" + (6 * i + 2) +
                ",'y':2,'z':2},'sizeX':0.5,'sizeY':0.5,'color':{'red':1,'green':1,'blue':1}}");
        }
        build("colors", commands.toArray(String[]::new));

        // Action
        JsonNode ended = waitFor(compute("colors", "{'device':'cpu'}").body().get("id").asText(),
            job -> List.of("done", "failed").contains(job.get("state").asText()));

        // Assert
        assertThat(ended.get("state").asText()).as(String.valueOf(ended.path("message"))).isEqualTo("done");
        String text = Files.readString(folder.resolve("environments/colors/radiosity.wrl"), StandardCharsets.UTF_8);
        assertThat(text).contains("rotation -1 0 0 1.5708", "colorPerVertex TRUE", "solid TRUE");
        double[] points = numbersOf(text, "point");
        double[] colors = numbersOf(text, "color Color \\{\\s*color");
        assertThat(colors).hasSameSizeAs(points);
        double[][] sums = new double[3][3];
        double top = 0;
        double right = 0;
        for ( int i = 0; i < points.length; i += 3 ) {
            right = Math.max(right, points[i]);
            top = Math.max(top, points[i + 2]);
            if ( points[i + 2] < 1.0e-6 ) {
                for ( int k = 0; k < 3; k++ ) {
                    sums[(int)(points[i] / 6.0)][k] += colors[i + k];
                }
            }
        }
        assertThat(right).isEqualTo(16.0);
        assertThat(top).isEqualTo(2.7);
        assertThat(sums[0][1] / sums[0][0]).isBetween(0.98, 1.02);
        assertThat(sums[0][2] / sums[0][0]).isBetween(0.98, 1.02);
        assertThat(sums[1][1] / sums[1][0]).isLessThan(0.7);
        assertThat(sums[1][2] / sums[1][1]).isBetween(0.9, 1.1);
        assertThat(sums[2][0] / sums[2][1]).isLessThan(0.7);
    }
}
