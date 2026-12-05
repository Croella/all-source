#pragma once

namespace killcam
{
    bool start(int milliseconds);
    void stop();
    void queue();
    bool pending();
    int resume(int milliseconds, int afterKillMs);
    bool track(scr_entref_t entref);
    bool untrack(scr_entref_t entref);
    bool focus(scr_entref_t entref);
    void set_entity(int clientNum, int entityNumber);
    int entity(int clientNum);
    void set_look_at(int clientNum, int entityNumber);
    int look_at(int clientNum);
}
