#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"

#include "java/io/File.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

/// Bytes read from the file at a time
static const int BLOCK_SIZE = 256;

GuiViewerCommandFilePoller::GuiViewerCommandFilePoller(const String &fileName):
    fileName(fileName), consumedBytes(0), lastStatus(PERSISTENCE_OK)
{
}

const String &
GuiViewerCommandFilePoller::getFileName() const
{
    return fileName;
}

long
GuiViewerCommandFilePoller::getConsumedBytes() const
{
    return consumedBytes;
}

int
GuiViewerCommandFilePoller::getLastStatus() const
{
    return lastStatus;
}

/** Pushes the command of a complete line, without its `\n`; TRUE when it is one */
/// BORROW: `queueRef`: valid during the call; never deleted here.
static BOOLEAN
pushLine(const String &text, GuiViewerCommandQueue *queueRef)
{
    String line = text.trim();
    /// OWN: deleted in this function.
    GuiViewerCommand *command;

    if ( line.isEmpty() ) {
        return FALSE;
    }
    command = GuiViewerCommand::fromJson(line);
    if ( command == NULL ) {
        return FALSE;
    }
    if ( queueRef != NULL ) {
        queueRef->push(*command);
    }
    delete command;
    return TRUE;
}

int
GuiViewerCommandFilePoller::poll(GuiViewerCommandQueue *queueRef)
{
    File file(fileName);
    /// OWN: deleted in this function.
    FilePersistenceElement *input;
    unsigned char block[BLOCK_SIZE];
    StringBuilder line;
    long size = 0;
    long position;
    long lineEnd;
    int pushed = 0;
    int count;
    int start;
    int i;

    lastStatus = PERSISTENCE_OK;
    if ( !file.isFile() ) {
        return 0;
    }
    input = FilePersistenceElement::open(fileName.c_str(), FilePersistenceElement::OPEN_READ);
    if ( input == NULL ) {
        lastStatus = PERSISTENCE_IO_ERROR;
        return 0;
    }
    lastStatus = input->length(&size);
    if ( lastStatus == PERSISTENCE_OK && size < consumedBytes ) {
        consumedBytes = 0;
    }
    if ( lastStatus == PERSISTENCE_OK && size > consumedBytes ) {
        lastStatus = input->seek(consumedBytes);
    }
    position = consumedBytes;
    lineEnd = consumedBytes;
    while ( lastStatus == PERSISTENCE_OK && position < size ) {
        count = size - position < BLOCK_SIZE ? (int)(size - position) : BLOCK_SIZE;
        lastStatus = input->readBytes(block, 0, count);
        if ( lastStatus != PERSISTENCE_OK ) {
            break;
        }
        start = 0;
        for ( i = 0; i < count; i++ ) {
            if ( block[i] != '\n' ) {
                continue;
            }
            line.append((const char *)block, start, i - start);
            if ( pushLine(line.toString(), queueRef) ) {
                pushed++;
            }
            line.setLength(0);
            start = i + 1;
            lineEnd = position + i + 1;
        }
        line.append((const char *)block, start, count - start);
        position += count;
    }
    input->close();
    delete input;
    // The lines pushed before a failure are not read again
    consumedBytes = lineEnd;
    return pushed;
}
