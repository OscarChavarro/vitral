#ifndef __TEST_TEMPORARY_FILE__
#define __TEST_TEMPORARY_FILE__

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "vsdk/toolkit/common/VSDK.h"

// Test support: a new empty file in $TMPDIR (or /tmp), removed when the
// object goes out of scope.
class TemporaryFile {
  private:
    char path[512];

  public:
    TemporaryFile() {
        const char *dir = getenv("TMPDIR");
        if ( dir == NULL || dir[0] == '\0' ) {
            dir = "/tmp";
        }
        snprintf(path, sizeof(path), "%s/vitralTestXXXXXX", dir);
        const int fd = mkstemp(path);
        if ( fd >= 0 ) {
            close(fd);
        }
        else {
            path[0] = '\0';
        }
    }

    ~TemporaryFile() {
        if ( path[0] != '\0' ) {
            remove(path);
        }
    }

    const char *name() const { return path; }

    // Replaces the content of the file
    void write(const unsigned char *bytes, int length) const {
        FILE *f = fopen(path, "wb");
        if ( f != NULL ) {
            fwrite(bytes, 1, ((size_t)(length)), f);
            fclose(f);
        }
    }
};

#endif
