#pragma once

namespace killcam
{
    bool start(int milliseconds);
    void stop();

    // Marks the kill at the current serverTime. Its footage is kept past the record window and
    // survives a checkpoint load, for resume() to replay later.
    void queue();
    // A queued killcam is waiting to be resumed on this map.
    bool pending();
    // Replays up to milliseconds ending afterKillMs past the queued kill. Returns the ms into the
    // replay at which the kill happens, or -1 if nothing was started.
    int resume(int milliseconds, int afterKillMs);
    // cgame is showing a replayed snapshot right now (main thread, from cgame draw code).
    bool on_screen();

    // Per-client killcamentity / killcamentitylookat, as in MP. Entity numbers, -1 for none.
    void set_entity(int clientNum, int entityNumber);
    int entity(int clientNum);
    void set_look_at(int clientNum, int entityNumber);
    int look_at(int clientNum);
}
