#include <cstring>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoiceTable.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatter.h"

/**
Appends the words of `descriptionRef`, the first one at the current `column`,
wrapped at the width of the help into lines that start at `wrapColumn`
*/
void
CommandLineChoiceTable::appendDescription(java::StringBuilder &out, const char *descriptionRef, int column, int wrapColumn) {
    int position = 0;
    const int length = static_cast<int>(strlen(descriptionRef));
    bool firstWord = true;
    while ( position < length ) {
        while ( position < length && descriptionRef[position] == ' ' ) {
            position++;
        }
        int end = position;
        while ( end < length && descriptionRef[end] != ' ' ) {
            end++;
        }
        if ( end == position ) {
            break;
        }
        const int wordLength = end - position;
        if ( !firstWord && column + 1 + wordLength > CommandLineHelpFormatter::getLineWidth() ) {
            out.append('\n');
            for ( int c = 0; c < wrapColumn; c++ ) {
                out.append(' ');
            }
            column = wrapColumn;
        } else if ( !firstWord ) {
            out.append(' ');
            column++;
        }
        for ( int c = position; c < end; c++ ) {
            out.append(descriptionRef[c]);
        }
        column += wordLength;
        firstWord = false;
        position = end;
    }
    out.append('\n');
}

void
CommandLineChoiceTable::append(
    java::StringBuilder &out,
    const java::String &indent,
    bool markdown,
    const CommandLineChoice *choicesRef,
    int choiceCount)
{
    int width = 0;
    for ( int i = 0; i < choiceCount; i++ ) {
        const int length = static_cast<int>(strlen(choicesRef[i].getName()));
        if ( length > width ) {
            width = length;
        }
    }
    int descriptionColumn = indent.length() + width + 2;
    const bool underName = CommandLineHelpFormatter::getLineWidth() - descriptionColumn < MINIMUM_DESCRIPTION_WIDTH;
    if ( underName ) {
        descriptionColumn = indent.length() + DESCRIPTION_UNDER_NAME_INDENT;
    }
    for ( int i = 0; i < choiceCount; i++ ) {
        /// BORROW: result of `CommandLineChoice::getDescription`; valid in this function; never
        /// deleted here.
        const char *descriptionRef = choicesRef[i].getDescription();
        const bool described = descriptionRef != nullptr && descriptionRef[0] != '\0';
        out.append(indent);
        if ( markdown ) {
            out.append('`');
            out.append(choicesRef[i].getName());
            out.append('`');
            if ( described ) {
                out.append(": ");
                out.append(descriptionRef);
            }
            out.append('\n');
            continue;
        }
        out.append(choicesRef[i].getName());
        if ( !described ) {
            out.append('\n');
        } else if ( underName ) {
            out.append('\n');
            for ( int c = 0; c < descriptionColumn; c++ ) {
                out.append(' ');
            }
            appendDescription(out, descriptionRef, descriptionColumn, descriptionColumn);
        } else {
            for ( int pad = static_cast<int>(strlen(choicesRef[i].getName())); pad < width + 2; pad++ ) {
                out.append(' ');
            }
            appendDescription(out, descriptionRef, descriptionColumn, descriptionColumn);
        }
    }
}
