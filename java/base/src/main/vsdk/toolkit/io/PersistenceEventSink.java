package vsdk.toolkit.io;

/** Receives the events reported by a `MonitoredPersistenceElement`. */
@FunctionalInterface
public interface PersistenceEventSink
{
    void accept(PersistenceEvent event);
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
