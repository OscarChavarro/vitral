package interiors.store;

import interiors.acoustics.AcousticSettings;
import interiors.acoustics.BspExporter;
import interiors.io.JsonFormat;
import interiors.mgf.MgfExport;
import interiors.mgf.MgfExporter;
import interiors.model.Environment;
import interiors.radiosity.RenderparkProgram;
import interiors.rules.InvalidCommandException;
import interiors.store.StoreException.Reason;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.TreeMap;

/** The files that are made from the environments of a folder, beside their descriptions */
public final class DerivedFiles
{
    public static final String MGF = "scene.mgf";
    /** The light of the environment: a mesh with colors, in VRML */
    public static final String RADIOSITY = "radiosity.wrl";
    /** What was said when it was computed, the last time */
    public static final String RADIOSITY_LOG = "radiosity.log";
    /** The space divided in cells, for the sound */
    public static final String BSP = "bsp.json";

    private static final String MANIFEST = "manifest.json";
    /** What they are made from: the environment without its sources and microphones, which have no light */
    private static final String BUILDING = "building";
    /** The same without its lights */
    private static final String OBSTACLES = "obstacles";
    private static final List<String> NAMES = List.of(MGF, RADIOSITY, RADIOSITY_LOG, BSP);
    private static final Map<String, String> EXPORTER = Map.of("MgfExporter", MgfExporter.VERSION);
    private static final Map<String, String> SOLVER =
        Map.of("MgfExporter", MgfExporter.VERSION, "rpk", RenderparkProgram.VERSION);
    private static final Map<String, Map<String, String>> TOOLS =
        Map.of(MGF, EXPORTER, RADIOSITY, SOLVER, RADIOSITY_LOG, SOLVER,
            BSP, Map.of("BspExporter", BspExporter.VERSION));

    private final EnvironmentStore store;
    /** The hash of each file that was read, because a solution has many MB */
    private final Map<String, KnownHash> hashes = new HashMap<>();

    private final Map<String, KnownBuilding> buildings = new HashMap<>();

    /**
    @param descriptionHash of the file whose building has the hashes
    @param obstaclesHash the one without its lights
    */
    private record KnownBuilding(String descriptionHash, String hash, String obstaclesHash)
    {
    }

    private record KnownHash(FileStamp stamp, String hash)
    {
    }

    /**
    A model of light that was made.

    @param name of the environment
    @param bytes of its file
    @param buildingHash of the building that it was made from
    */
    public record Model(String name, MgfExport content, byte[] bytes, String buildingHash)
    {
    }

    /** A derived file with its content */
    public record Content(DerivedFile state, byte[] bytes)
    {
    }

    public DerivedFiles(EnvironmentStore store)
    {
        this.store = store;
    }

    /** Writes the model of the environment that is in its file now */
    public synchronized Model makeMgf(String name)
    {
        byte[] description = store.readDescription(name);
        Environment environment = EnvironmentStore.parse(name, description);
        ByteArrayOutputStream content = new ByteArrayOutputStream();
        MgfExport result;
        try {
            result = MgfExporter.write(environment, content);
        }
        catch ( IOException e ) {
            throw new StoreException(Reason.NOT_SAVED, "The model of " + name + " cannot be made", e);
        }
        Model model = new Model(name, result, content.toByteArray(), hashOf(environment));
        save(name, MGF, model.bytes(), Map.of(BUILDING, model.buildingHash()));
        return model;
    }

    /** Divides the space of the environment that is in its file now */
    public synchronized BspExporter.Result makeBsp(String name, AcousticSettings settings)
    {
        Environment environment = EnvironmentStore.parse(name, store.readDescription(name));
        BspExporter.Result result = BspExporter.make(environment, settings);
        save(name, BSP, result.file(), Map.of(OBSTACLES, obstaclesHashOf(environment)));
        return result;
    }

    /** Saves the light of a model. It is already stale when the environment changed while it was computed */
    public synchronized void saveRadiosity(Model model, byte[] solution)
    {
        save(model.name(), RADIOSITY, solution, Map.of(BUILDING, model.buildingHash()));
    }

    public synchronized void saveRadiosityLog(Model model, String log)
    {
        save(model.name(), RADIOSITY_LOG, log.getBytes(StandardCharsets.UTF_8),
            Map.of(BUILDING, model.buildingHash()));
    }

    /** @return the ones that there are */
    public synchronized List<DerivedFile> list(String name)
    {
        List<DerivedFile> files = new ArrayList<>();
        for ( String file : NAMES ) {
            findState(name, file).ifPresent(files::add);
        }
        return files;
    }

    /** @return none when it was not made, or is not a derived file */
    public synchronized Optional<Content> find(String name, String file)
    {
        if ( !NAMES.contains(file) ) {
            return Optional.empty();
        }
        return store.readFile(name, file)
            .map(bytes -> new Content(stateOf(name, file, EnvironmentStore.hashOf(bytes)), bytes));
    }

    /** @return the same as `find`, without reading the file again when it did not change */
    public synchronized Optional<DerivedFile> findState(String name, String file)
    {
        if ( !NAMES.contains(file) ) {
            return Optional.empty();
        }
        Optional<FileStamp> stamp = store.findStamp(name, file);
        if ( stamp.isEmpty() ) {
            return Optional.empty();
        }
        String key = name + "/" + file;
        KnownHash known = hashes.get(key);
        if ( known == null || !known.stamp().equals(stamp.get()) ) {
            Optional<byte[]> bytes = store.readFile(name, file);
            if ( bytes.isEmpty() ) {
                return Optional.empty();
            }
            known = new KnownHash(stamp.get(), EnvironmentStore.hashOf(bytes.get()));
            hashes.put(key, known);
        }
        return Optional.of(stateOf(name, file, known.hash()));
    }

    private DerivedFile stateOf(String name, String file, String hash)
    {
        Manifest.Entry entry = readManifest(name).files().get(file);
        // Nothing says with what an unknown content was made
        boolean isStale = entry == null || !entry.hash().equals(hash) ||
            !entry.tools().equals(TOOLS.get(file)) ||
            findBuilding(name).filter(building -> entry.inputs().equals(inputsOf(file, building))).isEmpty();
        return new DerivedFile(file, hash, isStale);
    }

    private void save(String name, String file, byte[] content, Map<String, String> inputs)
    {
        Manifest manifest = readManifest(name);
        manifest.files().put(file, new Manifest.Entry(EnvironmentStore.hashOf(content),
            new TreeMap<>(inputs), new TreeMap<>(TOOLS.get(file))));
        // With a failure between both, the hash tells that the manifest is not the one of the file
        store.writeFile(name, file, content);
        store.writeFile(name, MANIFEST, JsonFormat.write(manifest).getBytes(StandardCharsets.UTF_8));
    }

    private static Map<String, String> inputsOf(String file, KnownBuilding building)
    {
        return file.equals(BSP) ? Map.of(OBSTACLES, building.obstaclesHash()) : Map.of(BUILDING, building.hash());
    }

    /** @return the building that is in the file now, or none when the file is damaged */
    private Optional<KnownBuilding> findBuilding(String name)
    {
        byte[] description = store.readDescription(name);
        String key = EnvironmentStore.hashOf(description);
        KnownBuilding known = buildings.get(name);
        if ( known == null || !known.descriptionHash().equals(key) ) {
            try {
                Environment environment = EnvironmentStore.parse(name, description);
                known = new KnownBuilding(key, hashOf(environment), obstaclesHashOf(environment));
            }
            catch ( StoreException e ) {
                return Optional.empty();
            }
            buildings.put(name, known);
        }
        return Optional.of(known);
    }

    private static String obstaclesHashOf(Environment environment)
    {
        return EnvironmentStore.hashOf(
            JsonFormat.write(environment.withoutLightsNorSound()).getBytes(StandardCharsets.UTF_8));
    }

    private static String hashOf(Environment environment)
    {
        return EnvironmentStore.hashOf(JsonFormat.write(environment.withoutSound()).getBytes(StandardCharsets.UTF_8));
    }

    private Manifest readManifest(String name)
    {
        try {
            return store.readFile(name, MANIFEST)
                .map(bytes -> JsonFormat.read(new String(bytes, StandardCharsets.UTF_8), Manifest.class))
                .filter(manifest -> manifest.files().values().stream().allMatch(DerivedFiles::isComplete))
                .orElseGet(Manifest::empty);
        }
        catch ( InvalidCommandException e ) {
            // What it describes can be made again
            return Manifest.empty();
        }
    }

    private static boolean isComplete(Manifest.Entry entry)
    {
        return entry != null && entry.hash() != null && entry.inputs() != null && entry.tools() != null;
    }
}
