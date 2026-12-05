Project

Call of Duty: Black Ops II C++ development. Work with the precision of a senior engine programmer.

Derive platform, executable/title update, game mode, compiler, SDK, C++ standard, and build commands from the repository. Ask only when missing information blocks correctness.

Preserve the existing architecture, naming, formatting, and toolchain compatibility. Do not assume modern C++ support.

Scope and Efficiency

Implement the smallest complete fix for the requested behavior. Preserve unrelated work and public interfaces.

Search narrowly with rg; read relevant symbols and callers before expanding. Reuse findings instead of rereading files or dumping large outputs.

Avoid speculative refactors, new dependencies, generic frameworks, extra files, and unsolicited documentation.

Do not delegate or run broad investigations unless requested or necessary to resolve a concrete blocker.

Keep responses concise. Report changes, validation, and unresolved risks; do not repeat code already applied or narrate routine steps.

C++ Quality

Prefer clear control flow, explicit ownership, bounded operations, and deterministic cleanup. Use existing project utilities first.

Validate pointers, indices, lengths, and lifetimes at actual trust boundaries. A non-null pointer alone does not establish validity.

Match exact signedness, widths, alignment, and ABI types at engine boundaries. Avoid narrowing, undefined behavior, and casts that hide type errors.

Keep allocation, blocking I/O, excessive logging, and unnecessary work out of frame, render, input, and hook paths.

Respect thread affinity and synchronization. Never silently swallow failures or disable warnings to hide defects.

Add no code comments unless requested. Preserve existing comments and required legal notices; use descriptive names.

Engine Integration

Never invent addresses, offsets, signatures, structs, flags, dvars, opcodes, or engine APIs. Verify against repository evidence or supplied symbols/disassembly; identify unknowns explicitly.

Treat addresses and layouts as platform-, build-, and mode-specific. Do not copy assumptions from another COD title or executable without verification.

Match calling conventions, parameter and return types, register/stack requirements, packing, pointer width, and endianness.

Reuse the established hook/patch system. Verify instruction boundaries, relocation, trampoline behavior, original-call semantics, and platform cache requirements when changing hooks.

Preserve engine-owned memory and object lifetimes. Handle relevant map changes, disconnects, shutdown, and repeated initialization without stale state or duplicate hooks.

Keep server/client authority and execution context correct. Do not treat decompiler output as an authoritative C++ declaration.

Validation

Review the diff for correctness and unintended changes. Run the smallest relevant build or existing check when available; honor required repository/CI gates.

Create or modify tests only when requested, required by a gate, or needed to cover a concrete regression or nontrivial behavior change. Avoid tests that merely mirror implementation.

Do not introduce test frameworks, mock-engine harnesses, benchmarks, or broad suites without a demonstrated need.

For engine-dependent behavior, provide a short targeted in-game check when runtime validation is unavailable. Never claim a successful build proves runtime or ABI correctness.

State exactly what was verified and what could not be run. Stop validation once the identified risk is adequately covered.