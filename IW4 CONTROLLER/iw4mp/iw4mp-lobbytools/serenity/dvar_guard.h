#pragma once

namespace dvarguard
{
    // Returns true if `name` falls in a dvar namespace (or exact-name list)
    // this session decided is unsafe to let an unauthenticated server (or
    // anything else routed through the engine's raw Dvar_SetFromStringByName
    // primitive) set outright. Exposed for exploit-tests to exercise the
    // same decision the live hook makes.
    bool IsBlockedDvarName(const char* name);
}
