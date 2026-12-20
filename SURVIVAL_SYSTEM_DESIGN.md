# SURVIVAL_SYSTEM_DESIGN

## Mode boundaries

Survival is independent from match/round Shooter state and should not use match lifecycle as its world lifecycle.

## Persistent player profile

Recommended persistent identity record:

- opaque world account/player ID;
- external/provider identity bindings;
- display-name/history;
- world membership;
- permissions/bans;
- last online/disconnect timestamps;
- creation/schema metadata.

Authentication is server-side. Existing identity/session keys can inform the design, but provider/session semantics require a protocol and trust review.

## Persistent inventory

Design inventory as transactional owned containers or slots:

- atomic source/destination move;
- stack splitting/merging;
- item instance ID for durable items;
- item/container version and ownership;
- server validation of reachability and capacity.

Every important operation must have an idempotency key/session sequence to prevent duplicate application on reconnect/retry.

## World state

Persist significant durable objects and deltas rather than inferred physics/cache/render state. World state should include:

- durable entities and placements;
- building pieces and ownership;
- containers and contents;
- resource-node state;
- region metadata;
- active/depleted/respawn timers where policy requires.

## Buildings and ownership

Building identity and owner/group permissions must be atomic. Placement, decay, repair and demolition should validate:

- server-side collision/world rules;
- authorized actor;
- required resources;
- ownership/permission;
- region write transaction;
- idempotency.

## Groups and permissions

Groups need persistent membership and role/permission records. Recommended permission categories include build, repair, inventory access, container access, door/lock access and administration. Access checks are server-side at operation time.

## Resource depletion/regeneration

Define node instances, depletion state and deterministic offline/online progression policy. Avoid continuous simulation of every node: cache an anchored `last_evaluated_at` and calculate elapsed eligible time safely on activation or scheduled offline jobs.

## Offline-world policy

An explicit policy is required:

- **Continuously progressing:** no entity/physics simulation off-grid; only policy-selected clocks (day/night, decay/regeneration if chosen).
- **Paused:** active-player interaction and physics.
- **Evaluated on access/restart:** region clocks, bounded offline regeneration/depletion and decay with documented caps.
- **Never simulated:** all entities in unloaded regions unless a region policy explicitly schedules them.

Elapsed time is based on monotonic wall-clock and UTC persisted timestamps; clock rollback/large-gap handling must be configured and capped.

## Disconnect/crash/restart/reconnect

- Unexpected disconnect: mark session stale, persist accepted state per transaction, keep durable entities/containers, and apply normal server-side disconnect policy.
- All players offline: unload active regions per policy; persist state; run no continuous physics.
- Normal shutdown: stop intake, flush accepted transactions/checkpoint, close DB, persist world clock.
- Crash: recover committed transactions and WAL/checkpoint; no assumption of uncommitted changes.
- Restart: load region index/config, recover DB, calculate offline policy from persisted clock, resume.
- Reconnect: authenticate new session; rebind to profile; restore authorized nearby state and session sequence; reject stale/replayed operations.

