#pragma once

namespace steamauth
{
    // Reads the Steam-AUTHENTICATED SteamID64 for a connected client
    // straight out of the server's own client_s array, bypassing anything
    // the client itself claims (gclient_s/userinfo-derived values, GSC
    // getPlayerXuid()-style script calls, etc. are all attacker-controlled
    // and exactly what a spoofer would fake). This is the same field
    // Steam's own GSClientApprove_t/GSClientDeny_t callback handlers
    // (sub_24BFD0/sub_24BE40 in the retail x64 binary) compare against when
    // Steam itself validates a client's auth ticket, so a mismatch between
    // this and any client-reported ID is a strong spoofing signal.
    //
    // Returns 0 if clientNum is out of range or the slot isn't active
    // (client_s's own state field, at +0, must be > 1 -- the same check
    // sub_238A10 uses to decide a slot is a real connected client).
    unsigned __int64 GetRealSteamId(int clientNum);
}
