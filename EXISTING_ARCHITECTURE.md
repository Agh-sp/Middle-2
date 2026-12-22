# EXISTING_ARCHITECTURE

## Scope and evidence

This repository is the `Agh-sp/Middle-2` origin as configured locally. Its codebase identifies as Hypersomnia. Findings below are source-verified in this checkout; items not represented by source are marked `UNKNOWN`.

## Entry point and top-level loop

- `src/main.cpp`: platform entry points (`main`/`WinMain`), command-line parsing, working-directory setup, and handoff to `work(...)`.
- `src/work.cpp`: top-level application flow, setup lifecycle, window/input/render orchestration, client/server/editor/test setup selection, and the main frame loop.
- `src/application/main/gl_thread.h`: GL-thread support and frame/buffer coordination.
- `src/work.cpp:8557` and surrounding code: main frame/render loop, with frame-buffer swap coordination around `src/work.cpp:8932-8976`.
- `src/work_result.h`: top-level work result contract.

Limitations: `work.cpp` is a large monolithic orchestration unit. Extracting an independently deployable server/survival runtime from it is not presently a documented or small change.

## Setup and application responsibilities

- `src/application/setups/all_setups.h`: setup variants include client and server (plus editor/test setups).
- `src/application/setups/client/client_setup.h`, `src/application/setups/client/client_setup.cpp`: client session, identity context, downloading, prediction, network receive/send and in-game setup.
- `src/application/setups/server/server_setup.h`, `src/application/setups/server/server_setup.cpp`: authoritative match setup, client state, network send/receive, arena lifecycle and server administration.
- `src/application/setups/server/server_vars.h`, `server_private_vars` in `server_setup.h`: public/private configuration.
- `src/application/main/dedicated_server_worker.hpp`: in-process dedicated server worker wrapper.

The dedicated server is not a separate process target from the `Hypersomnia` executable; CMake builds one `Hypersomnia` target and changes headless behavior by build switches. A separate process/target would need explicit architecture.

## Simulation

- `src/game/cosmos/cosmos_solvable_significant.h`: significant solvable state: entity pools, stepped clock, names and global state.
- `src/game/cosmos/cosmos_solvable.h`, `cosmos_solvable.cpp`, `cosmos_solvable.hpp`: solvable cosmos.
- `src/game/cosmos/cosmos_common_significant.h`, `cosmos_common_significant.cpp`: common content/significant state.
- `src/game/cosmos/cosmos.h`: cosmos composition.
- `src/game/cosmos/solvers/standard_solver.h`, `src/game/cosmos/solvers/standard_solver.cpp`: fixed-step solver and callbacks.
- `src/game/cosmos/cosmic_entropy.h`, `cosmic_entropy.cpp`: per-step entropy/input.

The solver uses significant/inferred separation. This is reusable infrastructure only if Survival adopts compatible state ownership and determinism constraints. Limits: current entity/mode coupling and shooter-oriented arenas/modes must be evaluated, not assumed reusable.

## Physics/collision/world

- `src/game/cosmos/cosmos_solvable.hpp` and entity components/stateless systems contain physics-oriented logic.
- `src/augs/math/` contains vector, rect, polygon and grid math.
- `src/augs/algorithm/` contains reusable generic algorithms including A*, BFS and grid helpers.
- Maps/arenas are loaded via `intercosm` and application arena code.
- `src/application/intercosm.h`: world/common significant state plus viewables.
- `src/application/arena/` and `src/application/setups/editor/`: arena/project loading and editing.

No repository-wide map format for a large continuous Survival world can be verified: existing `intercosm`/arena appears match/map-oriented. Large continuous coordinates, chunk format and region activation are `UNKNOWN` and need prototypes.

## Rendering and audiovisual

- `src/augs/graphics/renderer.h/.cpp`, `renderer_backend.h/.cpp`, `renderer_command*`: renderer command abstraction/backend.
- `src/view/`, `src/augs/drawing/`, `src/augs/graphics/`: 2D drawing, viewables, shaders, FBOs and texture/atlas systems.
- `src/view/rendering_scripts/illuminated_rendering.h`: lighting-related rendering entry.
- `src/game/components/light_component.h/.cpp`, `src/game/cosmos/cosmos_light_settings.h`: in-world light components/settings.
- `src/game/stateless_systems/particles_existence_system.cpp` and continuous-particle components: particle behavior.
- `src/augs/audio/`, `src/application/setups/test_mode_sound_clock.h`: audio backend/context and application timing.

Reusable: command-buffer-style 2D renderer, texture atlases, 2D viewables and existing lighting/particle components. Missing/unverified: scalable streaming for very large persistent worlds, Survival content pipeline, dynamic weather system, persistent environmental LOD policy and lower-end GPU budgets.

## Networking

- `src/application/network/server_adapter.h`, `client_adapter.h` and implementations: yojimbo/netcode abstraction.
- `src/application/network/network_adapters.h`: shared adapter/configuration.
- `src/application/network/game_channel_type.h`, payload/net message types: channels and messages.
- `src/application/setups/server/server_handle_payload.hpp`, `client_handle_payload.hpp`: payload handling.
- `src/application/setups/server/server_setup.cpp`: authoritative tick collection, client entropies and state sends.
- `src/application/setups/client/client_setup.cpp`: send/receive/prediction/download behavior.
- `src/application/network/simulation_receiver.h`: client-side simulation receive/reconciliation.

Capabilities verified: authoritative server/client split, UDP/netcode, WebRTC support switches, payload channels, state snapshots, entropy collection and identity handshake/key support. No reconnect/resume as a persistent identity is guaranteed: reconnection within this architecture should be evaluated as server session behavior, not persistent-world resume.

## Serialization

- `src/augs/readwrite/`: binary/JSON serialization machinery.
- `src/application/intercosm_io.hpp`: intercosm common/significant binary serialization.
- `src/application/setups/server/crash_recovery/server_recovery_serialize.cpp`: ranked match recovery binary format.
- `src/application/setups/server/crash_recovery/server_recovery_worker.h/.cpp`: asynchronous atomic recovery-file writes.
- `src/application/config_json_table.cpp`: JSON configuration persistence.

Existing binary serializers are suitable for engine state but are not evidence of database durability or safe schema evolution for Survival.

## Resources/assets/audio/UI

- `hypersomnia/content/`, `hypersomnia/detail/`, `src/game/assets/`, `src/view/viewables/`: project content and runtime resource/viewable structures.
- `src/application/gui/`, `src/view/game_gui/`, `src/augs/misc/imgui/`: ImGui/application UI.
- `src/augs/audio/`: OpenAL-oriented audio.
- `src/augs/texture_atlas/`: atlas loading/build support.

No formal production Survival art/content pipeline was verified.

## Configuration/logging/build

- `CMakeLists.txt`: central build, switches and `Hypersomnia` target.
- `hypersomnia/default_config.json`, `src/application/config_json_table.cpp`: configuration.
- `src/augs/log*`: logging.
- `docker-compose.yaml`, `README_SERVER.md`, `Dockerfile`: dedicated server deployment.
- `CMakeLists.txt:BUILD_HEADLESS`, `HEADLESS`, `HYPERSOMNIA_BARE`, networking/window options: server/headless build switches.

## Database dependencies

No project C++ database driver/library (SQLite/PostgreSQL/etc.) was verified in `CMakeLists.txt` or `src/application`. There are SQLite references in repository test/local-testing/site scripts, but they are not evidence of a game-engine persistence dependency.

## Tests

- CMake unit-test switch `BUILD_UNIT_TESTS`.
- `src/augs/unit_tests.cpp`, `src/fp_consistency_tests.cpp`, `src/game/other_unit_tests.cpp`, Catch and many `*_tests.cpp` files.
- `CMakeLists.txt:2592`: unit-test/FP consistency invocation pattern.
- Repository `.claude/skills/local-testing/` is operational tooling, not a general CI design.

Exact portable test command and CI coverage should be verified before roadmap execution.

## Executive findings

1. **Verified existing architecture:** see the entry point, setup, cosmos/solver, renderer, network, serialization and deployment sections above.
2. **Actual limitations:** no verified C++ database dependency, no independent Survival runtime, no persistent region format, and no match-independent reconnect policy.
3. **Feasibility:** persistent Survival is feasible but requires separate server/runtime and persistence prototypes.
4. **Recommended server:** Option B—independent Survival dedicated-server process/target with narrowly justified reusable project libraries.
5. **Recommended database:** no final choice yet; require embedded/server DB and backup/migration prototypes. The C++ engine has no verified DB dependency.
6. **Shooter independence:** keep the existing target/setup; initial Survival work in a separate target/process and data/config namespace.
7. **Major risks:** match coupling, DB selection/durability, region scale, reconnect semantics, far coordinates, renderer streaming and unsupported capacity claims.
8. **Required prototypes:** independent target, DB transactions/recovery, reconnect protocol, region partition, renderer streaming and large-world coordinates.
9. **Development order:** baselines → prototypes → authoritative core → client/content → deployment/soak.
10. **Estimated complexity:**

| Subsystem | Relative complexity | Basis |
|---|---|---|
| Independent server target/process | High | `work.cpp`, setup and CMake extraction boundaries |
| Persistence/DB/migrations/backup | High | no verified C++ DB dependency |
| Identity/auth/reconnect | High | existing identity concepts are match-oriented |
| Inventory/containers/buildings/groups | Very high | transactional server authority required |
| Region/world partition | Very high | format/scale/physics/network unverified |
| Offline policy/time | High | clock and bounded catch-up policy required |
| Network protocol/state interest | High | existing transport reusable only after extraction review |
| Renderer/content/world streaming | Very high | existing 2D base, unknown Survival/low-end budgets |
| Shooter isolation/regression | Medium/high | clear process boundary should reduce coupling |
| Deployment/operations | Medium/high | Docker/headless exists; Survival persistence operations do not |

## PROMPT 001 re-audit against the current checkout

The current `main` checkout is `780af23`; local `origin/main` is the same commit. The repository's tracked/untracked dirty state was preserved and was not cleaned.

### Survival implementation actually present

The repository contains a Survival-oriented test scene, not a verified persistent multiplayer Survival server or world:

- `src/application/setups/test_scene_setup.h` defines `test_scene_type::SURVIVAL_MODE`, `survival_resource_type`, `survival_build_mode`, local build/inventory UI state and Survival entity ID lists.
- `src/application/setups/test_scene_setup.cpp` generates a Survival island and implements test-scene gathering/build/craft behavior.
- `src/game/components/sentience_component.h` contains synchronized test Scene Survival counters and an equipped-tool field.
- `src/game/components/resource_node_component.h` contains a minimal resource-node component with hit points.
- `src/game/stateless_systems/item_system.cpp` contains resource collectible handling used by the experiment.
- `src/game/organization/all_entity_types.h`, `all_components_declaration.h` and `all_component_includes.h` register pieces of this experiment.

This is not evidence of persistent player profiles, persistent world regions, a database, independent dedicated process, server-authoritative multiplayer mutation, reconnect/resume, group permissions or backup/recovery.

### Responsibilities and boundaries for the current code

- `test_scene_setup` owns local test-scene state and advancement.
- `sentience_component` is synchronized scene state, not a persistent profile or database-backed inventory.
- `resource_node_component` is a lightweight in-world component, not a persistent depletion/regeneration service.
- `server_setup` and `client_setup` remain match/arena-oriented according to their setup and payload responsibilities.
- `intercosm` remains the repository's arena/world serialization container and is not evidence of a region-partitioned persistent database world.

### Actual limitations found again

- No independent Survival executable target/process is verified.
- No C++ database dependency or Survival schema is verified.
- No persistent player/world/profile/container/building ownership transaction boundary is verified.
- No region/chunk format and activation policy is verified.
- No persistent reconnect/resume protocol is verified.
- No production Survival asset pipeline or measured lower-end renderer budget is verified.

### Current non-source changes

The audit did not modify source or repository configuration. The existing dirty CMake/streflop changes and existing untracked dependency/build artifacts remain untouched.

