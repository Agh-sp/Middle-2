# SURVIVAL_FEASIBILITY_REPORT

## Conclusion

Persistent multiplayer Survival is **feasible architecturally**, but not by relabeling or extending the existing match server in place. The repository has reusable 2D rendering, cosmos/solver, networking, serialization and dedicated-server concepts, but the persistent world, long-lived identity/session policy, transactional persistence and region activation needed by Survival are not verified.

## Existing capabilities relevant to Survival

- Authoritative fixed-step cosmos/solver (`standard_solver`, `cosmos_solvable_significant`).
- Client/server networking via yojimbo/netcode and payload channels.
- Binary serialization and recovery-file infrastructure.
- Headless/dedicated-server build and Docker deployment concepts.
- 2D renderer, lighting components, particles, atlas/assets and UI.
- Identity key/session and server-key concepts.

## Verified limitations

1. No persistent Survival runtime/schema/process was found.
2. No C++ database dependency was verified.
3. Existing `server_setup` is match/arena-oriented and also performs substantial top-level/server lifecycle duties.
4. Existing crash recovery is match snapshot-oriented and `#if CRASH_RECOVERY` optional.
5. No verified online/offline chunk activation policy or persistent region partitioner.
6. No measured large-world coordinate/partition/network/database budget.
7. Reconnection and unexpected-disconnection resume need explicit Survival design; existing session behavior is match-oriented.
8. Existing content/world format appears arena/intercosm/map-oriented, not necessarily persistent region storage.

## Server-option comparison

### Option A: reuse existing server architecture with independent Survival runtime

- **Feasibility:** Moderate.
- **Required:** a Survival setup/runtime separated from match `server_setup`, reuse of networking/solver/common libraries, a persistence and identity boundary.
- **Complexity:** Moderate/high due to `work.cpp`, setup variant and arena/match coupling.
- **Performance:** potentially avoids duplicate transport/engine code, but match assumptions can constrain the world.
- **Maintenance:** medium/high risk from shared process/config/lifecycle coupling.
- **Shooter compatibility:** only if carefully isolated behind separate build targets/runtime modules.

### Option B: independent Survival server process using reusable project libraries

- **Feasibility:** High.
- **Required:** reusable low-level libraries or extraction; independent executable/target; shared protocol/client asset/render layers only where justified.
- **Complexity:** high initially, lower long-term for isolated operations.
- **Performance:** can tune tick/persistence/region systems independently.
- **Maintenance:** lower cross-mode lifecycle risk.
- **Shooter compatibility:** strongest isolation if process boundaries and shared dependencies are controlled.

### Option C: separate server technology while retaining compatible client rendering/assets

- **Feasibility:** source-verified only for client; server technology is independent.
- **Required:** protocol implementation, client integration, server DB/runtime and asset/content compatibility.
- **Complexity:** highest for maintaining two C++/network ecosystems and protocol compatibility.
- **Performance:** potentially appropriate for DB/web services but depends on technology choices.
- **Maintenance:** highest risk of protocol and behavior divergence.
- **Shooter compatibility:** isolated but expensive.

## Recommendation

Recommend **Option B**: an independent Survival dedicated server target/process, with explicit reuse of verified reusable libraries (math, 2D renderer-only client side, serializer primitives, networking transport adapters if extracted) and no direct reuse of match `server_setup` internals. Shooter remains operational through its existing `Hypersomnia` target.

## Renderer feasibility

The existing 2D renderer can be a base for top-down Survival and already has 2D commands, FBO support, texture atlases, lighting components and particle systems. It cannot be assumed sufficient until prototyping:

- very large camera/world streaming;
- Survival content and animation budgets;
- environmental/weather/day-night integration;
- low-end GPU/RAM render workload;
- avoiding significant changes to Shooter rendering.

## Database recommendation

No database dependency exists in the C++ engine. Recommend not introducing one by convenience. Require a persistence prototype and deployment evaluation. A transactional embedded or client/server DB can be evaluated based on the independent server process and deployment model; final choice remains a prototype result, not a preference. SQLite may be operationally attractive for single-owner low-availability deployment but must be proven for concurrency/backup/long-term growth; a server DB may be better for multi-process/HA operations. No final engine C++ dependency selection is made here.

## Required prototypes

1. Independent Survival executable target starts/stops and isolates Shooter.
2. Network transport round trip and reconnect/resume identity.
3. Database transaction and recovery under process crash.
4. Region/chunk load activation/unload and persistence.
5. 2D world streaming/render workload.
6. Large-world coordinate and floating-point behavior.

## PROMPT 001 current-checkout correction

The current checkout contains an in-process Survival-oriented test scene rather than a persistent Survival product implementation. This changes the maturity assessment:

- Do not count `test_scene_setup.cpp` Survival code as persistent multiplayer implementation.
- Do not count synchronized sentience counters or resource-node components as database-backed inventory/persistence.
- Do not count the existing dedicated `Hypersomnia` headless build as an independent Survival process.
- Do not count arena/intercosm serialization as a region-partitioned persistent world.

Consequently, Option B remains the recommended direction only as an architectural recommendation for later prototypes. No final server process, database technology, protocol or world partition is implemented or selected by the audit.
