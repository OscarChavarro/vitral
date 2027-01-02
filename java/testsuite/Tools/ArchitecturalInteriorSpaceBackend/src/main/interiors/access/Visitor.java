package interiors.access;

import interiors.acoustics.AcousticSettings;
import interiors.acoustics.BspExport;
import interiors.acoustics.BspExporter;
import interiors.radiosity.RadiosityQueue;
import interiors.store.DerivedFile;
import interiors.store.DerivedFiles;
import interiors.store.EnvironmentState;
import interiors.store.MeshMaker;
import interiors.store.SoundFolder;
import interiors.store.Workspace;

/**
Who makes a request, and what is allowed.

@param workspace the environments that are seen
@param meshes the ones of those environments
@param files what is made from those environments
@param jobs the calculations of light of those environments
@param sounds the files that their sources can have
@param news where the others know what was made
@param editor whether it can change them
*/
public record Visitor(Workspace workspace, MeshMaker meshes, DerivedFiles files, RadiosityQueue jobs,
    SoundFolder sounds, News news, boolean editor)
{
    /** What is made without a command, and so the workspace does not tell */
    public interface News
    {
        void created(String name);

        void fileMade(String name, DerivedFile file);
    }

    /** @param file what is known of the file of a model that was just made */
    public record MadeModel(DerivedFile file, DerivedFiles.Model model)
    {
    }

    /** The same of a space that was just divided, and the time that it took */
    public record MadeBsp(DerivedFile file, BspExport content, long milliseconds)
    {
    }

    /** @throws ReadOnlyException when it can only look */
    public void checkEditor()
    {
        if ( !editor ) {
            throw new ReadOnlyException();
        }
    }

    public EnvironmentState create(String name)
    {
        checkEditor();
        EnvironmentState state = workspace.create(name);
        news.created(name);
        return state;
    }

    public MadeBsp makeBsp(String name, AcousticSettings settings)
    {
        checkEditor();
        BspExporter.Result made = files.makeBsp(name, settings);
        DerivedFile file = files.findState(name, DerivedFiles.BSP).orElseThrow();
        news.fileMade(name, file);
        return new MadeBsp(file, made.content(), made.milliseconds());
    }

    public MadeModel makeMgf(String name)
    {
        checkEditor();
        DerivedFiles.Model model = files.makeMgf(name);
        DerivedFile file = files.findState(name, DerivedFiles.MGF).orElseThrow();
        news.fileMade(name, file);
        return new MadeModel(file, model);
    }
}
