package application;

import vsdk.toolkit.gui.WindowSystemOptions;

public class AwtJogl4MainThread implements Runnable
{
    private final SceneEditorOptions options;
    private final WindowSystemOptions windowOptions;

    public AwtJogl4MainThread(SceneEditorOptions options, WindowSystemOptions windowOptions)
    {
        this.options = options;
        this.windowOptions = windowOptions;
    }

    @Override
    public void run()
    {
        new AwtJogl4SceneEditorApplication(options, windowOptions);
    }
}
