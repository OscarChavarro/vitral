package interiors.server;

import com.sun.net.httpserver.HttpExchange;
import com.sun.net.httpserver.HttpServer;
import interiors.access.Problem;
import interiors.access.Visitor;
import interiors.io.JsonFormat;
import interiors.mcp.McpAnswer;
import interiors.mcp.McpEndpoint;
import interiors.radiosity.JobState;
import interiors.radiosity.RadiosityDevice;
import interiors.radiosity.RadiosityJob;
import interiors.radiosity.RadiosityQuality;
import interiors.radiosity.RadiosityQueue;
import interiors.radiosity.RenderparkProgram;
import interiors.shape.BuildingMesh;
import interiors.store.DerivedFile;
import interiors.store.DerivedFiles;
import interiors.store.EnvironmentChange;
import interiors.store.EnvironmentStore;
import interiors.store.MeshMaker;
import interiors.store.MeshState;
import interiors.store.SoundFolder;
import interiors.store.Workspace;
import java.io.IOException;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.net.InetSocketAddress;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import vsdk.toolkit.common.logging.Logger;

/**
Gives the environments of a folder by HTTP, only to this computer. The requests are in the README.
*/
public final class BackendServer implements AutoCloseable
{
    private static final String ADDRESS = "127.0.0.1";
    private static final int LARGEST_BODY = 4 * 1024 * 1024;
    private static final String ENVIRONMENTS = "environments";

    private final HttpServer server;
    private final ExecutorService executor = Executors.newCachedThreadPool();
    private final EventStream events = new EventStream();
    private final McpEndpoint agents = new McpEndpoint();
    private final MeshMaker meshes;
    private final DerivedFiles files;
    private final RadiosityQueue jobs;
    private final AccessPolicy policy;

    /**
    @param sounds the folder of the files of the sources
    @param port 0 for a free one
    @param program the one that computes the light
    @param timeoutSeconds the longest time of a calculation
    */
    public BackendServer(EnvironmentStore store, SoundFolder sounds, int port, RenderparkProgram program,
        int timeoutSeconds) throws IOException
    {
        Workspace workspace = new Workspace(store, this::publishChange);
        meshes = new MeshMaker(workspace, this::publishMesh);
        files = new DerivedFiles(store);
        jobs = new RadiosityQueue(files, program, timeoutSeconds, this::publishJob);
        policy = new AccessPolicy(workspace, meshes, files, jobs, sounds, new Visitor.News() {
            @Override
            public void created(String name)
            {
                events.publish("created", Map.of("name", name));
            }

            @Override
            public void fileMade(String name, DerivedFile file)
            {
                publishFile(name, file);
            }
        });
        server = HttpServer.create(new InetSocketAddress(ADDRESS, port), 0);
        server.setExecutor(executor);
        server.createContext("/", this::handle);
    }

    public void start()
    {
        server.start();
    }

    public int getPort()
    {
        return server.getAddress().getPort();
    }

    @Override
    public void close()
    {
        events.close();
        meshes.close();
        jobs.close();
        server.stop(0);
        executor.shutdownNow();
    }

    private void publishChange(EnvironmentChange change)
    {
        events.publish("environment", change);
        meshes.update(change.name());
    }

    private void publishMesh(MeshState state)
    {
        if ( state.failure() == null ) {
            events.publish("mesh", Map.of("name", state.name(), "revision", state.revision()));
        }
        else {
            events.publish("meshFailure", state.failure());
        }
    }

    private void publishJob(RadiosityJob job)
    {
        if ( job.state() == JobState.DONE ) {
            files.findState(job.name(), DerivedFiles.RADIOSITY).ifPresent(file -> publishFile(job.name(), file));
        }
        events.publish("job", job);
    }

    private void publishFile(String name, DerivedFile file)
    {
        events.publish("file", Map.of("name", name, "file", file));
    }

    private void handle(HttpExchange exchange)
    {
        try ( exchange ) {
            try {
                answer(exchange, policy.admit(exchange.getRequestHeaders()));
            }
            catch ( HttpProblem e ) {
                send(exchange, Problem.of(e.getStatus(), e.getCode(), e.getMessage()));
            }
            catch ( RuntimeException e ) {
                Problem problem = Problem.of(e);
                if ( problem.status() == Problem.INTERNAL ) {
                    report(e);
                }
                send(exchange, problem);
            }
        }
        catch ( IOException e ) {
            // The other side went away, and there is nobody to tell
        }
    }

    private void answer(HttpExchange exchange, Visitor visitor) throws IOException
    {
        // Not decoded: no valid address has a %
        String[] path = exchange.getRequestURI().getRawPath().substring(1).split("/", -1);
        boolean isEnvironments = path[0].equals(ENVIRONMENTS);
        if ( path.length == 1 && path[0].equals("events") ) {
            checkMethod(exchange, "GET");
            events.serve(exchange);
        }
        else if ( path.length == 1 && path[0].equals("mcp") ) {
            checkMethod(exchange, "POST");
            McpAnswer answer = agents.answer(visitor, exchange.getRequestHeaders()::getFirst, readText(exchange));
            if ( answer.body() == null ) {
                exchange.sendResponseHeaders(answer.status(), -1);
            }
            else {
                send(exchange, answer.status(), answer.body());
            }
        }
        else if ( path.length == 1 && path[0].equals("catalog") ) {
            checkMethod(exchange, "GET");
            send(exchange, 200, JsonFormat.writeLine(CatalogAnswer.make()));
        }
        else if ( path.length == 1 && isEnvironments ) {
            if ( checkMethod(exchange, "GET", "POST").equals("GET") ) {
                send(exchange, 200, EnvironmentList.of(visitor));
            }
            else {
                send(exchange, 201, visitor.create(readBody(exchange, CreateRequest.class).name()));
            }
        }
        else if ( path.length == 2 && isEnvironments ) {
            checkMethod(exchange, "GET");
            send(exchange, 200, visitor.workspace().getState(path[1]));
        }
        else if ( path.length == 3 && isEnvironments && path[2].equals("commands") ) {
            checkMethod(exchange, "POST");
            send(exchange, 200, edit(visitor, path[1], readBody(exchange, EditRequest.class)));
        }
        else if ( path.length == 3 && isEnvironments && path[2].equals("meshes") ) {
            checkMethod(exchange, "GET");
            sendMesh(exchange, visitor, path[1]);
        }
        else if ( path.length == 3 && isEnvironments && path[2].equals("mgf") ) {
            checkMethod(exchange, "POST");
            send(exchange, 200, export(visitor, path[1]));
        }
        else if ( path.length == 3 && isEnvironments && path[2].equals("bsp") ) {
            checkMethod(exchange, "POST");
            Visitor.MadeBsp made = visitor.makeBsp(path[1],
                readBody(exchange, BspRequest.class).toSettings());
            send(exchange, 200, new BspAnswer(path[1], made.file(), made.content(), made.milliseconds()));
        }
        else if ( path.length == 3 && isEnvironments && path[2].equals("radiosity") ) {
            checkMethod(exchange, "POST");
            send(exchange, 202, compute(visitor, path[1], readBody(exchange, RadiosityRequest.class)));
        }
        else if ( path[0].equals("jobs") && path.length <= 2 ) {
            answerJobs(exchange, visitor, path.length == 2 ? path[1] : null);
        }
        else if ( path.length == 3 && isEnvironments && path[2].equals("sounds") ) {
            checkMethod(exchange, "GET");
            send(exchange, 200, SoundList.of(visitor, path[1]));
        }
        else if ( path.length == 3 && isEnvironments && path[2].equals("files") ) {
            checkMethod(exchange, "GET");
            send(exchange, 200, FileList.of(visitor, path[1]));
        }
        else if ( path.length == 4 && isEnvironments && path[2].equals("files") ) {
            checkMethod(exchange, "GET");
            sendFile(exchange, findFile(visitor, path[1], path[3]));
        }
        else if ( path.length == 3 && isEnvironments && path[2].equals("checks") ) {
            checkMethod(exchange, "POST");
            EditRequest request = readBody(exchange, EditRequest.class);
            if ( request.command() == null || request.action() != null ) {
                throw new HttpProblem(400, "malformed", "A check has a command");
            }
            send(exchange, 200, CheckAnswer.of(
                visitor.workspace().check(path[1], revisionOf(request), request.command())));
        }
        else {
            throw new HttpProblem(404, "unknownAddress", "There is nothing in this address");
        }
    }

    private static void sendMesh(HttpExchange exchange, Visitor visitor, String name) throws IOException
    {
        MeshState state;
        try {
            state = visitor.meshes().waitFor(name);
        }
        catch ( InterruptedException e ) {
            throw new HttpProblem(503, "notReady", "The mesh of " + name + " is not ready");
        }
        if ( state.failure() != null ) {
            send(exchange, new Problem(
                422, "meshFailure", state.failure().message(), state.failure().elements(), state.revision()));
            return;
        }
        BuildingMesh mesh = state.mesh();
        send(exchange, 200, JsonFormat.writeLine(
            new MeshAnswer(
                name, state.revision(), mesh.points(), mesh.surfaces(), mesh.walls(), mesh.openings())));
    }

    private static EnvironmentChange edit(Visitor visitor, String name, EditRequest request)
    {
        visitor.checkEditor();
        long revision = revisionOf(request);
        if ( (request.action() == null) == (request.command() == null) ) {
            throw new HttpProblem(400, "malformed", "An edit has a command or an action, and not both");
        }
        if ( request.command() != null ) {
            return visitor.workspace().execute(name, revision, request.command());
        }
        return switch ( request.action() ) {
            case "undo" -> visitor.workspace().undo(name, revision);
            case "redo" -> visitor.workspace().redo(name, revision);
            default -> throw new HttpProblem(400, "malformed", "The actions are undo and redo");
        };
    }

    private static ExportAnswer export(Visitor visitor, String name)
    {
        Visitor.MadeModel made = visitor.makeMgf(name);
        return new ExportAnswer(name, made.file(), made.model().content());
    }

    private static RadiosityJob compute(Visitor visitor, String name, RadiosityRequest request)
    {
        visitor.checkEditor();
        return visitor.jobs().submit(name,
            request.quality() == null ? RadiosityQuality.DRAFT : request.quality(),
            request.device() == null ? RadiosityDevice.GPU : request.device());
    }

    /** @param id null for all of them */
    private static void answerJobs(HttpExchange exchange, Visitor visitor, String id) throws IOException
    {
        if ( id == null ) {
            checkMethod(exchange, "GET");
            send(exchange, 200, new JobList(visitor.jobs().list()));
            return;
        }
        Optional<RadiosityJob> job;
        if ( checkMethod(exchange, "GET", "DELETE").equals("DELETE") ) {
            visitor.checkEditor();
            job = visitor.jobs().cancel(id);
        }
        else {
            job = visitor.jobs().find(id);
        }
        send(exchange, 200, job.orElseThrow(
            () -> new HttpProblem(404, "unknownJob", "There is no calculation " + id)));
    }

    private static DerivedFiles.Content findFile(Visitor visitor, String name, String file)
    {
        return visitor.files().find(name, file).orElseThrow(
            () -> new HttpProblem(404, "unknownFile", name + " has no file " + file));
    }

    private static void sendFile(HttpExchange exchange, DerivedFiles.Content content) throws IOException
    {
        // The browser saves it, and does not show it as a page
        exchange.getResponseHeaders().set("Content-Type", "application/octet-stream");
        exchange.getResponseHeaders().set("ETag", "\"" + content.state().hash() + "\"");
        exchange.getResponseHeaders().set("X-Is-Stale", String.valueOf(content.state().isStale()));
        sendBytes(exchange, 200, content.bytes());
    }

    private static long revisionOf(EditRequest request)
    {
        if ( request.revision() == null ) {
            throw new HttpProblem(400, "malformed", "The request has no revision");
        }
        return request.revision();
    }

    private static String checkMethod(HttpExchange exchange, String... allowed)
    {
        String method = exchange.getRequestMethod();
        if ( !List.of(allowed).contains(method) ) {
            exchange.getResponseHeaders().set("Allow", String.join(", ", allowed));
            throw new HttpProblem(405, "wrongMethod", "This address has " + String.join(" and ", allowed));
        }
        return method;
    }

    private static <T> T readBody(HttpExchange exchange, Class<T> type) throws IOException
    {
        return JsonFormat.read(readText(exchange), type);
    }

    private static String readText(HttpExchange exchange) throws IOException
    {
        // A page of another site cannot send this type without asking first
        String mediaType = String.valueOf(exchange.getRequestHeaders().getFirst("Content-Type"));
        if ( !mediaType.split(";")[0].trim().equalsIgnoreCase("application/json") ) {
            throw new HttpProblem(415, "wrongMediaType", "The body must be application/json");
        }
        byte[] body = exchange.getRequestBody().readNBytes(LARGEST_BODY + 1);
        if ( body.length > LARGEST_BODY ) {
            throw new HttpProblem(413, "tooLarge", "The body has more than " + LARGEST_BODY + " bytes");
        }
        return new String(body, StandardCharsets.UTF_8);
    }

    private void report(RuntimeException problem)
    {
        StringWriter text = new StringWriter();
        problem.printStackTrace(new PrintWriter(text));
        Logger.reportMessage(this, Logger.ERROR, "handle", text.toString());
    }

    private static void send(HttpExchange exchange, Problem problem) throws IOException
    {
        send(exchange, problem.status(), new ProblemAnswer(
            problem.code(), problem.message(), problem.elements(), problem.revision()));
    }

    private static void send(HttpExchange exchange, int status, Object body) throws IOException
    {
        send(exchange, status, JsonFormat.write(body));
    }

    private static void send(HttpExchange exchange, int status, String json) throws IOException
    {
        byte[] bytes = json.getBytes(StandardCharsets.UTF_8);
        exchange.getResponseHeaders().set("Content-Type", "application/json; charset=utf-8");
        sendBytes(exchange, status, bytes);
    }

    private static void sendBytes(HttpExchange exchange, int status, byte[] bytes) throws IOException
    {
        exchange.getResponseHeaders().set("Cache-Control", "no-store");
        exchange.getResponseHeaders().set("X-Content-Type-Options", "nosniff");
        exchange.sendResponseHeaders(status, bytes.length);
        exchange.getResponseBody().write(bytes);
    }
}
