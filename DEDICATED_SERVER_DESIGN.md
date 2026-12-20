# DEDICATED_SERVER_DESIGN

## Recommended process

An independent Survival dedicated-server target/process using reusable project libraries where explicitly justified.

## Responsibilities

- authenticate and authorize players;
- own authoritative Survival world simulation;
- validate gameplay operations;
- manage regions/interest;
- own DB transaction boundary;
- send snapshots/deltas;
- manage session/reconnect;
- provide admin/health/metrics;
- graceful/crash shutdown.

## Shooter separation

Do not place Survival runtime into `server_setup`, match `clean_round_state`, arena lifecycle or `work.cpp` setup variant initially. A separate CMake target/process is the strongest isolation.

## Existing server reuse

Reuse can be evaluated for:

- 3rd-party transport adapters;
- binary serialization primitives;
- generic math/cosmos pieces;
- logging/config helpers.

Reuse of `server_setup` should be avoided unless extraction is proven and ownership boundaries are clear. Existing match-specific transport payload/state assumptions must be audited.

## Tick schedule

No fixed capacity or tick is promised. Prototype candidates must be measured. Separate:

- network receive;
- world/region fixed tick;
- persistence flush;
- metrics/backup tasks.

Avoid DB calls in simulation hot-loop unless measured and transaction boundaries allow.

## Connection lifecycle

- handshake/identity;
- authenticated session binding;
- profile/permissions load;
- world join/interest subscription;
- snapshot/streaming;
- operation input;
- disconnect grace;
- stale-session cleanup.

## Reconnection

Persistent profile is not a network session. Reconnect is a new authenticated session bound to the same profile, subject to anti-replay, old-session invalidation and state catch-up.

## Normal/crash shutdown

- normal: ingress stop, settle accepted operations, flush/checkpoint DB, close network cleanly;
- crash: OS/process recovery; DB transaction/WAL recovery; accept no implicit in-memory commits;
- restart: load canonical state and offline policy.

## Health/deployment

Define process/container health, structured logs, metrics, graceful stop, file/DB volume ownership and backup. Docker/deployment is currently shooter/dedicated-server oriented; Survival volume/migrations/backups need separate documentation.

