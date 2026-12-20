# IMPLEMENTATION_ROADMAP

## Phase 0: baselines

### Task 0.1 Normal/headless Shooter regression baseline
- Objective: record build/run/test baseline without source changes.
- Verified dependencies: `CMakeLists.txt`, `src/main.cpp`, `src/work.cpp`, headless switches.
- Expected changes: no source in this prompt.
- Strategy: document exact commands/configuration and known failures.
- Acceptance: baseline recorded and reproducible.
- Automated tests: existing unit-test invocation.
- Manual tests: Shooter join/headless start.
- Regression: none.
- Rollback: no changes.

## Phase 1: prototypes

### Task 1.1 Independent Survival server target
- Objective: start/stop minimal process independent of Shooter.
- Verified dependencies: CMake target patterns, headless mode.
- Files expected: CMake and new Survival process files; exact paths UNKNOWN until architecture prototype.
- Strategy: Option B target with no match server internals initially.
- Acceptance: clean startup/shutdown/health; Shooter target unaffected.
- Automated: process and exit tests.
- Manual: run alongside Shooter.
- Regression: normal/headless Shooter builds.
- Rollback: disable target in CMake.

### Task 1.2 Persistence transaction prototype
- Objective: prove crash-safe transactions and migrations.
- Verified dependencies: no C++ DB dependency.
- Files: UNKNOWN; technology selection pending.
- Strategy: choose candidates, implement minimal profile/inventory/container transaction.
- Acceptance: crash/restart, no partial/duplicate operation, restore drill.
- Automated: transaction, replay, migration tests.
- Manual: kill/restart/restore.
- Regression: Shooter unaffected.
- Rollback: remove target/dependency.

### Task 1.3 Transport/reconnect prototype
- Objective: authenticated session reconnect and replay protection.
- Verified dependencies: existing `client_adapter/server_adapter`, identity code.
- Files: expected within network/application boundaries; exact UNKNOWN.
- Strategy: independent Survival protocol on extracted transport where viable.
- Acceptance: disconnect/reconnect/resume, stale replay rejected.
- Automated: packet/session tests.
- Manual: network loss/disconnect.
- Regression: existing Shooter payload tests.
- Rollback: disable protocol/target.

### Task 1.4 Region partition prototype
- Objective: load/activate/flush/unload representative regions.
- Dependencies: coordinate/world/renderer/network measurements.
- Files: UNKNOWN.
- Strategy: synthetic world and benchmark candidate scales.
- Acceptance: correct flush/drain, no double ownership, measurable budgets.
- Automated: region crossing/unload/reload tests.
- Manual: traverse borders.
- Regression: Shooter world/match loading.
- Rollback: prototype only.

### Task 1.5 2D streaming/render prototype
- Objective: prove Survival camera/world streaming on existing renderer.
- Dependencies: renderer/atlas/viewables/lighting/particles.
- Files: UNKNOWN until prototype design.
- Strategy: synthetic streaming scene with representative assets.
- Acceptance: measurable FPS/GPU/RAM/draw-call and no Shooter visual regression.
- Automated: where feasible; rendering smoke.
- Manual: low-end hardware.
- Regression: Shooter render.
- Rollback: prototype assets/code isolated.

## Phase 2: authoritative core

- **Task 2.1 Survival identity/profile**
  - Objective: create server-authoritative profile/account binding and session identity.
  - Dependencies: 1.3 transport prototype; existing identity/session/server-key source.
  - Files: UNKNOWN until protocol/target prototype.
  - Strategy: separate provider binding and persistent profile; no match state reuse.
  - Acceptance: authenticated profile, permission, reconnect and ban tests.
  - Automated: identity binding/replay/permission tests.
  - Manual: disconnect/reconnect and invalid-session tests.
  - Regression: Shooter identity/server-key flows.
  - Rollback: disable target/profile migration.
- **Task 2.2 Inventory and containers**
  - Objective: durable transactional inventory/container operations.
  - Dependencies: 1.2 DB prototype.
  - Files: UNKNOWN.
  - Strategy: source/destination transaction, item identity, idempotency and server reachability checks.
  - Acceptance: no lost/duplicated items under retries/crash.
  - Automated: transaction/crash/concurrency/property tests.
  - Manual: transfer/reconnect/container edge cases.
  - Regression: Shooter inventory untouched.
  - Rollback: disable Survival feature/database target.
- **Task 2.3 Operation sequencing/idempotency**
  - Objective: prevent replay or duplicate important operations.
  - Dependencies: 1.3 protocol and 1.2 persistence.
  - Files: UNKNOWN.
  - Strategy: operation/session sequence plus persistent idempotency records.
  - Acceptance: replay/stale/ambiguous operations do not mutate twice.
  - Automated: replay, retry and crash tests.
  - Manual: packet loss/reconnect tests.
  - Regression: Shooter protocol tests.
  - Rollback: revert protocol target.
- **Task 2.4 Buildings and ownership**
  - Objective: persistent placement/repair/demolition and atomic ownership.
  - Dependencies: region prototype, inventory and permissions.
  - Files: UNKNOWN.
  - Strategy: server validation and region transaction.
  - Acceptance: authorized-only changes; no partial ownership/build commits.
  - Automated: placement/permission/transaction tests.
  - Manual: build/repair/demolish/reconnect.
  - Regression: Shooter entity/physics unchanged.
  - Rollback: disable Survival runtime.
- **Task 2.5 Groups and permissions**
  - Objective: persistent membership and role checks.
  - Dependencies: profile and operations.
  - Files: UNKNOWN.
  - Strategy: normalized group/role/permission records and server-side checks.
  - Acceptance: membership and permission changes are transactional and enforced.
  - Automated: role/permission matrix tests.
  - Manual: invite/kick/member reconnect.
  - Regression: Shooter admin/accounting unaffected.
  - Rollback: disable group subsystem.
- **Task 2.6 Resource nodes/offline policy**
  - Objective: persistent depletion/regeneration and bounded offline advancement.
  - Dependencies: region prototype and world clock.
  - Files: UNKNOWN.
  - Strategy: anchored timers, deterministic scheduled evaluation and clock rollback/cap policy.
  - Acceptance: deterministic offline catch-up/no unbounded simulation.
  - Automated: clock, depletion and restart soak tests.
  - Manual: shutdown/restart/resource observation.
  - Regression: Shooter resource/match behavior unchanged.
  - Rollback: disable policy and retain persistent node state.
- **Task 2.7 Region persistence**
  - Objective: load/flush/unload durable regions atomically.
  - Dependencies: 1.4 region and 1.2 DB prototypes.
  - Files: UNKNOWN.
  - Strategy: drain, transaction commit and eviction.
  - Acceptance: no overlapping writes/lost regions.
  - Automated: crossing/load/flush/crash tests.
  - Manual: border travel and forced shutdown.
  - Regression: Shooter arena loading.
  - Rollback: prototype target only.
- **Task 2.8 Reconnect/resume**
  - Objective: profile-bound reconnect and state catch-up.
  - Dependencies: 1.3 protocol and 2.1 identity.
  - Files: UNKNOWN.
  - Strategy: new session bound to profile, stale invalidation and snapshot/delta.
  - Acceptance: reconnect progresses from authoritative state; stale replay rejected.
  - Automated: disconnect/reconnect/resync tests.
  - Manual: loss/crash/session switch.
  - Regression: Shooter reconnect.
  - Rollback: disable resume protocol.

## Phase 3: client/content

- **Task 3.1 Independent Survival client setup**
  - Objective: join/render Survival server without changing Shooter setup.
  - Dependencies: protocol and 1.5 renderer prototype.
  - Files: UNKNOWN.
  - Acceptance: join/disconnect/resume smoke.
  - Automated: protocol/client integration tests.
  - Manual: client smoke.
  - Regression: Shooter client.
  - Rollback: feature-gate/remove target.
- **Task 3.2 Environment assets and animations**
  - Objective: production 2D environments and character/environment animation.
  - Dependencies: 1.5 renderer prototype and accepted art budget.
  - Files: UNKNOWN.
  - Strategy: Survival content pack isolated from Shooter assets.
  - Acceptance: art-direction review and budget gates.
  - Automated: asset/load/render smoke.
  - Manual: visual/hardware review.
  - Regression: Shooter presentation unchanged.
  - Rollback: disable Survival content pack.
- **Task 3.3 Lighting/weather/day-night**
  - Objective: integrated Survival atmospheric systems.
  - Dependencies: renderer/atmosphere prototype and server canonical clock.
  - Files: UNKNOWN.
  - Strategy: server state/clock with client visual interpolation; no match rendering changes.
  - Acceptance: deterministic clock/weather and lower-end performance gates.
  - Automated: time/weather state tests and render smoke.
  - Manual: day/night/weather visual review.
  - Regression: Shooter lighting unchanged.
  - Rollback: disable Survival atmosphere pack.
- **Task 3.4 Professional Survival UI**
  - Objective: Survival-specific UI using existing UI where appropriate.
  - Dependencies: independent client setup.
  - Files: UNKNOWN.
  - Strategy: separate Survival UI state and screens.
  - Acceptance: navigation/accessibility/input smoke and no Shooter UI regression.
  - Automated: UI/state tests where framework supports.
  - Manual: usability/platform review.
  - Regression: Shooter UI.
  - Rollback: disable Survival UI branch.
- **Task 3.5 Audio and particles**
  - Objective: production Survival audio/particle effects.
  - Dependencies: audio/particle prototypes and art budget.
  - Files: UNKNOWN.
  - Strategy: separate Survival banks/config and budgeted effects.
  - Acceptance: load/mix/particle budget and no leaks.
  - Automated: asset/load tests.
  - Manual: audio/visual hardware review.
  - Regression: Shooter audio/particle behavior.
  - Rollback: disable Survival asset bank.

No placeholder art as final.

## Phase 4: deployment/operations

- **Task 4.1 migrations/backups**
  - Objective: versioned migrations and database-native or logical backups.
  - Dependencies: DB prototype.
  - Files: UNKNOWN.
  - Acceptance: upgrade/rollback/restore drill passes.
  - Automated: migration/restore tests.
  - Manual: stop/backup/restore.
  - Regression: Shooter deployment unchanged.
  - Rollback: pre-migration backup.
- **Task 4.2 health/metrics/graceful process**
  - Objective: process health, structured logs/metrics and graceful/crash shutdown.
  - Dependencies: independent target.
  - Files: UNKNOWN.
  - Acceptance: clean stop flushes; crash recovers committed state.
  - Automated: process/health/crash tests.
  - Manual: SIGTERM/SIGKILL/container stop.
  - Regression: Shooter dedicated server.
  - Rollback: previous process target.
- **Task 4.3 deployment/restore drills**
  - Objective: repeatable Docker/volume/process deployment and restore.
  - Dependencies: 4.1-4.2.
  - Files: UNKNOWN; existing Docker/deployment patterns may be reused.
  - Acceptance: clean deploy and restore in isolated environment.
  - Automated: deployment smoke.
  - Manual: operator drill.
  - Regression: Shooter Docker/server.
  - Rollback: prior deployment.

