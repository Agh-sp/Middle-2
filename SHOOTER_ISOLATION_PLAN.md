# SHOOTER_ISOLATION_PLAN

## Protection boundary

Shooter's existing `Hypersomnia` target and match setup remain the default and must not be modified unless a verified shared dependency requires it. Survival should be introduced behind separate build/runtime boundaries.

## Existing Shooter surfaces

- Entry/top loop: `src/main.cpp`, `src/work.cpp`.
- Match setup: `src/application/setups/server/server_setup.h/.cpp`, `client_setup.h/.cpp`.
- Cosmos/solver: `src/game/cosmos/`, `standard_solver`.
- Arena/map: `src/application/arena/`, `src/application/setups/editor/`, `intercosm`.
- Networking: `src/application/network/`.
- Rendering: `src/view/`, `src/augs/graphics/`.
- UI/config: `src/application/gui/`, `src/view/game_gui/`, `hypersomnia/default_config.json`.

## Recommended isolation

1. Keep `Hypersomnia` target and Shooter setup variant unchanged for initial Survival implementation.
2. Add a separate Survival server target/process in CMake, not a Survival branch inside `server_setup`.
3. Put Survival-specific persistence, commands, state and modes outside Shooter match code.
4. Reuse only explicitly justified libraries:
   - generic math/algorithms;
   - transport/crypto primitives only after an extraction/integration review;
   - rendering/assets on client side only with a compatibility budget.
5. Use separate configuration namespaces/files and separate process ports/data directories.
6. Do not alter `work.cpp` setup variants unless a shared startup capability is required and regression-tested.

## Shared-code decision gate

Before moving code into a shared library, document:

- the repeated code/function;
- why copy/isolation is more expensive or unsafe;
- Shooter and Survival dependency direction;
- ABI/build-switch impact;
- tests covering both modes;
- rollback that excludes Survival.

No shared database or Survival state should leak into Shooter structs or match serialization.

## Regression gates

- Shooter client/server smoke join.
- Existing match tick/round behavior.
- Map load/save/editor playtest.
- Existing network payload round trip.
- Existing crash recovery test if enabled.
- Headless dedicated server startup.
- CMake builds for normal and headless configurations.
- No Survival-only C++ database or runtime symbols linked into Shooter unless approved.

## Rollback

- Survival server target disabled; existing CMake target retained.
- Survival data/config directories not read by Shooter.
- Shooter changes, if any, reverted or feature-gated and re-tested.
