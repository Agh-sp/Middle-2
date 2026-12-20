# DATABASE_DESIGN

## Status

No C++ DB dependency was verified. Final database selection is blocked on persistence/backup/concurrency deployment prototypes.

## Evaluation criteria

- existing project dependencies;
- concurrent access;
- transactions;
- integrity;
- backup/recovery;
- deployment;
- migrations;
- maintainability.

## Candidate model

Evaluate:

- a transactional embedded database for a single-process authoritative server;
- a server database for higher concurrency/operations;
- a separate web/account service if it is already present.

Do not assume one is popular/best; benchmark and deployment-test candidates.

## Ownership and transactional boundaries

One authoritative database transaction should cover:

- inventory source/destination;
- container identity/content;
- building ownership/placement;
- permission-sensitive operation;
- idempotency record.

World regions are persisted with dirty/lock ownership; a server process must not write overlapping regions unsafely.

Avoid partial inventory/building/world commits. Important operations use explicit transaction and idempotency.

## Suggested logical tables

- `schema_migrations`, `world_metadata`;
- `accounts`, `player_profiles`, `provider_bindings`;
- `groups`, `group_members`, `permissions`;
- `regions`, `region_snapshots`, `world_objects`;
- `building_instances`, `building_permissions`;
- `containers`, `container_slots`, `item_instances`;
- `player_inventory_*` or normalized inventory;
- `resource_nodes`;
- `operation_log/idempotency`;
- `sessions/reconnect_tokens` if server-owned.

Names are design suggestions, not verified existing APIs or files.

## Schema/migrations

- forward-only numbered migrations;
- schema version record;
- backup before migration;
- forward/rollback test;
- no in-place Survival startup that silently modifies Shooter data;
- migration dry-run and restore rehearsal.

## Backup/recovery

- scheduled logical or database-native backup;
- copy consistency with WAL/checkpoints;
- encrypted transport/storage as deployment policy;
- restore drill;
- point-in-time or snapshot policy selected by DB candidate;
- retain pre-migration backup.

## Consistency

Server operation should use compare-and-set/optimistic locking or DB transactions. Reconnect/retry must not duplicate item moves or grants.

