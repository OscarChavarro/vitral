package interiors.server;

import com.sun.net.httpserver.Headers;
import interiors.access.Visitor;
import interiors.radiosity.RadiosityQueue;
import interiors.store.DerivedFiles;
import interiors.store.MeshMaker;
import interiors.store.SoundFolder;
import interiors.store.Workspace;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.regex.Pattern;

/**
Says who makes each request. Every request goes through here. Today it is always the user of this computer,
who can do everything.

A page of another site can make the browser of the user send requests to this computer. It is known by the name
that it calls (`Host`), or by where it comes from (`Origin`).
*/
final class AccessPolicy
{
    private static final Set<String> LOCAL_NAMES = Set.of("127.0.0.1", "localhost", "[::1]");
    private static final Pattern PORT = Pattern.compile(":[0-9]{1,5}$");
    private static final String SCHEME = "http://";

    private final Workspace workspace;
    private final MeshMaker meshes;
    private final DerivedFiles files;
    private final RadiosityQueue jobs;
    private final SoundFolder sounds;
    private final Visitor.News news;

    AccessPolicy(Workspace workspace, MeshMaker meshes, DerivedFiles files, RadiosityQueue jobs, SoundFolder sounds,
        Visitor.News news)
    {
        this.workspace = workspace;
        this.meshes = meshes;
        this.files = files;
        this.jobs = jobs;
        this.sounds = sounds;
        this.news = news;
    }

    /** @throws HttpProblem when it is not allowed */
    Visitor admit(Headers headers)
    {
        List<String> hosts = headers.getOrDefault("Host", List.of());
        if ( hosts.size() != 1 || !isLocal(hosts.get(0)) ) {
            throw new HttpProblem(403, "unknownHost", "This computer is not called with that name");
        }
        for ( String origin : headers.getOrDefault("Origin", List.of()) ) {
            if ( !origin.startsWith(SCHEME) || !isLocal(origin.substring(SCHEME.length())) ) {
                throw new HttpProblem(403, "unknownOrigin", "Only the pages of this computer are answered");
            }
        }
        return new Visitor(workspace, meshes, files, jobs, sounds, news, true);
    }

    private static boolean isLocal(String host)
    {
        return LOCAL_NAMES.contains(PORT.matcher(host).replaceFirst("").toLowerCase(Locale.ROOT));
    }
}
