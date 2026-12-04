package vsdk.toolkit.environment.material;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.EnumSource;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

class ShadingTypeTest
{
    @ParameterizedTest
    @EnumSource(ShadingType.class)
    void given_aType_when_convertingItsCode_then_theSameTypeIsObtained(ShadingType type)
    {
        // Action
        ShadingType converted = ShadingType.fromCode(type.getCode());

        // Assert
        assertThat(converted).isSameAs(type);
    }

    @ParameterizedTest
    @ValueSource(ints = {-1, 5, Integer.MAX_VALUE})
    void given_anUnknownCode_when_convertingIt_then_gouraudIsObtained(int code)
    {
        // Action
        ShadingType converted = ShadingType.fromCode(code);

        // Assert
        assertThat(converted).isSameAs(ShadingType.GOURAUD);
    }

    @Test
    void given_theLastType_when_askingForTheNext_then_theFirstOneIsObtained()
    {
        // Action
        ShadingType afterFlat = ShadingType.FLAT.next();
        ShadingType afterLast = ShadingType.COOK_TERRANCE.next();

        // Assert
        assertThat(afterFlat).isSameAs(ShadingType.GOURAUD);
        assertThat(afterLast).isSameAs(ShadingType.NOLIGHT);
    }
}
