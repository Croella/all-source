#pragma once

// Config files, ported from h1_cfg (H1 CFG 0.13.2): `exec <file>` loads a .cfg from redux\cfg, redux, players or the
// game folder (the game's own exec runs the ones it ships when none is found there) and queues its commands; the
// queue runs on the game's main thread, up to 4096 commands a frame, and `wait [frames]` in it pauses that many
// frames (1 without a number). Also `vstr <name>` (runs a set / seta string or a string dvar), `cfg_exec` (exec),
// `cfg_stop` (drops the queue and releases what it holds) and `cfg_status`.
// `set <name> <value>` / `seta`: a game dvar is set; any other name is a string for vstr (Quake's way, for named binds
// and toggles). seta saves either to redux\cfg\vars.cfg: strings are loaded at start, saved dvars set again over the
// game's value; a later set / seta changes what's saved, `unseta` stops saving it. `cfg_vars` lists them.
// +action injection: the game's binding commands (+attack / -attack, +actionslot 1, weapnext, ...) run from the
// console and cfgs, pressed and released as a key would. `bind <key> <commands>` with anything but a single binding
// command is a cfg bind: the press queues it (waits work), the release of a +x bind queues -x; `unbind`, `cfg_binds`.
// The queue is dropped when a match ends. Not ported: h1_cfg's yawspeed and code dump commands and the Kitty modules
// (H1 and its launcher only).
namespace cfg
{
    // Adds or takes over the commands. Call once the game's init is done (saturn; its init runs on a loader thread).
    void install();

    // Runs the queue; called once a frame (the console's draw hook). The queue runs on the thread of the first call
    // until the key events' thread calls it (the hook runs on a loading thread first).
    void frame();

    // The tokenized command, when it's a binding command and no command of its own: pressed or released. False when
    // it isn't one (the console's command runner, before dvars).
    bool action();

    // A key event (the console's key hook, console closed): true when a cfg bind takes it, the game doesn't see it.
    bool key_event(int local_client_num, int key, bool down);
}
