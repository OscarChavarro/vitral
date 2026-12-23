package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver;

import java.io.BufferedReader;
import java.io.FileReader;
import java.io.IOException;
import java.util.concurrent.atomic.AtomicLong;

/**
The resident memory budget of a solve (doc/discontinuityMeshing.md,
decision 15). On a machine without swap a process that keeps allocating
past the free memory does not fail: the kernel reclaims the page cache,
then thrashes, and the machine stops responding long before the out of
memory killer acts. The solver checks the resident size of the process
per patch and per block of its phases, and stops once it is over the
budget, with an error, while the machine still has room. The size is read
at most once per CHECK_INTERVAL_NANOSECONDS among all the workers (a read
per check cost more system time than the solve of a small scene). The first
check over the budget trips the guard; afterwards every check reports it,
without reading again. Shared by the workers.

Java adaptation: the C++ guard reads the resident pages of /proc/self/statm
and multiplies them by sysconf(_SC_PAGESIZE), and the physical memory is
sysconf(_SC_PHYS_PAGES) times the page size. Java has no sysconf, so the
resident size is the VmRSS line of /proc/self/status (kB, the same resident
set) and the physical memory the MemTotal line of /proc/meminfo (kB, the
total that _SC_PHYS_PAGES counts). Both are 0 where the files do not
exist, which disables the guard, as in C++. The resident size of a Java
process includes the committed heap of the virtual machine.
*/
public final class MemoryGuard {
    private static final long CHECK_INTERVAL_NANOSECONDS = 10000000L;
    private static final long BYTES_PER_KIB = 1024L;

    private final long limitBytes;
    private final AtomicLong trippedBytes; // 0, or the resident size that tripped the guard
    private final AtomicLong nextCheck; // System.nanoTime of the next read

    /**
    @param inLimitBytes the budget; 0 or less: none
    */
    public MemoryGuard(long inLimitBytes) {
        limitBytes = inLimitBytes;
        trippedBytes = new AtomicLong(0);
        // Java's System.nanoTime may be negative: the first check is always due
        nextCheck = new AtomicLong(Long.MIN_VALUE);
    }

    /** The value in kB of the line of a /proc file that starts with key, in bytes; 0 when unknown */
    private static long procKilobytes(String file, String key) {
        try ( BufferedReader reader = new BufferedReader(new FileReader(file)) ) {
            String line = reader.readLine();
            while ( line != null ) {
                if ( line.startsWith(key) ) {
                    long kilobytes = 0;
                    for ( int i = key.length(); i < line.length(); i++ ) {
                        final char c = line.charAt(i);
                        if ( c >= '0' && c <= '9' ) {
                            kilobytes = 10 * kilobytes + (c - '0');
                        }
                        else if ( kilobytes > 0 ) {
                            break;
                        }
                    }
                    return kilobytes * BYTES_PER_KIB;
                }
                line = reader.readLine();
            }
        }
        catch ( IOException e ) {
            return 0;
        }
        return 0;
    }

    /** The resident size of the process, in bytes; 0 when unknown */
    public static long residentBytes() {
        return procKilobytes("/proc/self/status", "VmRSS:");
    }

    /** The physical memory of the machine, in bytes; 0 when the system does not tell */
    public static long physicalBytes() {
        return procKilobytes("/proc/meminfo", "MemTotal:");
    }

    /** True when the resident size is (or was once) over the budget; reads it at most once per interval */
    public boolean check() {
        if ( limitBytes <= 0 ) {
            return false;
        }
        if ( trippedBytes.get() != 0 ) {
            return true;
        }
        // One worker reads: the one that moves the next check time forward
        final long now = System.nanoTime();
        final long due = nextCheck.get();
        if ( now < due || nextCheck.getAndSet(now + CHECK_INTERVAL_NANOSECONDS) != due ) {
            return false;
        }
        return checkNow();
    }

    /** As check, reading the resident size now */
    public boolean checkNow() {
        if ( limitBytes <= 0 ) {
            return false;
        }
        if ( trippedBytes.get() != 0 ) {
            return true;
        }
        final long resident = residentBytes();
        if ( resident > limitBytes ) {
            trippedBytes.set(resident);
            return true;
        }
        return false;
    }

    public boolean isTripped() {
        return trippedBytes.get() != 0;
    }

    public long getTrippedBytes() {
        return trippedBytes.get();
    }

    public long getLimitBytes() {
        return limitBytes;
    }
}
