package vsdk.toolkit.gui.dialog.components;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class DialogFileFilterTest
{
    @Test
    void given_suffixInAnyCase_when_filteringPaths_then_acceptsTheFilesWithItAndTheDirectories()
    {
        // 1. Arrange
        DialogFileFilter filter = new DialogFileFilter("OBJ", "obj Alias/Wavefront text mesh");

        // Action
        boolean accepted1 = filter.accepts("/a/b/model.Obj", false);
        boolean accepted2 = filter.accepts("/a/b/folder", true);
        boolean accepted3 = filter.accepts("/a/b/model.ply", false);
        boolean accepted4 = filter.accepts("/a/b/obj", false);
        // A name that only has the suffix or ends with the dot is not accepted
        boolean accepted5 = filter.accepts(".obj", false);
        boolean accepted6 = filter.accepts("model.", false);
        String description = filter.description();

        // Assert
        assertThat(accepted1).isTrue();
        assertThat(accepted2).isTrue();
        assertThat(accepted3).isFalse();
        assertThat(accepted4).isFalse();
        assertThat(accepted5).isFalse();
        assertThat(accepted6).isFalse();
        assertThat(description).isEqualTo("obj Alias/Wavefront text mesh (*.obj)");
    }
}
