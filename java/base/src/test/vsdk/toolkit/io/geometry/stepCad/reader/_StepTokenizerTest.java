package vsdk.toolkit.io.geometry.stepCad.reader;

import java.io.ByteArrayInputStream;
import java.nio.charset.StandardCharsets;
import java.util.Map;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class _StepTokenizerTest
{
    private static Map<Integer, _StepEntity> parse(String text)
        throws Exception
    {
        return _StepTokenizer.parse(new ByteArrayInputStream(
            text.getBytes(StandardCharsets.UTF_8)));
    }

    @Test
    void given_dataSection_when_parsing_then_splitsAtTopLevelOnly()
        throws Exception
    {
        // 1. Arrange
        String text = "HEADER;\nFILE_NAME('x;y');\nENDSEC;\nDATA;\n" +
            "#1=NAME('a;b,(c''d)',(#2,(#3)),.T.);\n" +
            "#2=( A() B('))') );\n" +
            "garbage;\n#x=FOO(1);\n#4=BAR;\n#5 FOO(1);\n" +
            "#7 = lower ( 1.5E0 , $ ) ;\n" +
            "#6=FOO(1;\n#8=FOO(1);\n" +
            "ENDSEC;\nEND-ISO-10303-21;\n";

        // Action
        Map<Integer, _StepEntity> entities = parse(text);

        // Assert
        assertThat(entities.keySet()).containsExactlyInAnyOrder(1, 2, 7);
        assertThat(entities.get(1).getName()).isEqualTo("NAME");
        assertThat(entities.get(1).getParams()).containsExactly(
            "'a;b,(c''d)'", "(#2,(#3))", ".T.");
        assertThat(entities.get(2).getName()).isEqualTo(_StepEntity.COMPLEX_NAME);
        assertThat(entities.get(2).getParams()).containsExactly("( A() B('))') )");
        assertThat(entities.get(7).toString())
            .isEqualTo("#7=LOWER[1.5E0, $]");
    }

    @Test
    void given_textsWithoutSections_when_parsing_then_throws()
    {
        // Action / Assert
        assertThatThrownBy(() -> parse("HEADER;\nENDSEC;\n"))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("'DATA;'");
        assertThatThrownBy(() -> parse("DATA;\n#1=A(1);\n"))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("'ENDSEC;'");
    }

    @Test
    void given_parameterTokens_when_decoding_then_givesTheirValues()
    {
        // Action / Assert
        assertThat(_StepTokenizer.parseRef(" #12 ")).isEqualTo(12);
        assertThat(_StepTokenizer.parseDouble(" -1.5E2 ")).isEqualTo(-150.0);
        assertThat(_StepTokenizer.parseAggregate(" (1, (2,3) ,'x,y') "))
            .containsExactly("1", "(2,3)", "'x,y'");
        assertThat(_StepTokenizer.parseAggregate("()")).isEmpty();
        assertThat(_StepTokenizer.splitTopLevelParams("a,")).containsExactly("a");
        assertThat(_StepTokenizer.splitTopLevelParams(",a"))
            .containsExactly("", "a");
        assertThatThrownBy(() -> _StepTokenizer.parseRef("12"))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("reference");
        assertThatThrownBy(() -> _StepTokenizer.parseRef(" "))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> _StepTokenizer.parseAggregate("#1"))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("aggregate");
        assertThatThrownBy(() -> _StepTokenizer.parseAggregate("(1,(2)"))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("Unterminated");
    }
}
