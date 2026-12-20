# WORLD_PARTITIONING_DESIGN

## Not fixed yet

No arbitrary size is proposed. Existing renderer, world representation and network architecture are insufficiently measured for a final size.

## Layer separation

- persistence region;
- simulation region;
- network interest area;
- render streaming tile/chunk.

They may share coordinates but must not be forced to equal.

## Candidate prototypes

Prototype at least three scales in project-native units and compare:

- small (high region count);
- medium;
- large (low region count).

Metrics:

- load/unload cost;
- entity count;
- DB dirty-region/transaction cost;
- packet replication count;
- render draw/stream cost;
- crossing-region behavior.

## Spatial index

Maintain:

- region key from canonical position;
- active-region set;
- region-to-entity index;
- interest-to-region set;
- pending dirty regions.

## Large-world coordinates

Use an explicitly selected canonical representation and test long-distance, border crossing and save/load precision. Existing `vec2` should be compared to 64-bit fixed or 64-bit world-coordinate/higher-level local-coordinate schemes.

## Loading policy

Load for active players and scheduled systems. Evict only after drain/flush. Prefer bounded hysteresis to avoid thrashing at borders.

## Offline policy

Only scheduled region clocks/decay/resource policy advance offline; active physics and all-player-offline regions may remain paused. Apply elapsed policy once or via bounded incremental windows after restart.

