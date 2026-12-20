# PERSISTENT_WORLD_DESIGN

## World model

Use fixed-point or sufficiently large 64-bit world coordinates for the final persistence format. Existing engine coordinate types should be measured before choice. No arbitrary chunk size is justified without renderer/network/DB measurements.

## Regions/chunks

Recommended architecture: region-based persistent storage plus renderer/network interest areas. Do not equate database region size, simulation region size and client interest radius.

Initial prototype candidates must be benchmarked:

- 256 m? 512 m? 1 km? physical units are project-dependent; no final size.
- interest radius derived from camera/visibility and network budget.
- region activation based on players/active jobs.

The correct candidate is to be selected by prototypes, not an assumed “Rust-like” chunk.

## Coordinates and precision

Measure existing `vec2` storage and physics precision. For persistence:

- keep authority at server canonical units;
- avoid repeated float round trips;
- define conversion at region boundaries;
- test far-coordinate behavior and floating-point stability.

## Partitioning

Recommended components:

- spatial index (region/chunk key);
- active region set;
- interest manager;
- entity location index;
- persistence dirty-region set;
- unload/flush worker.

## Loading/unloading

Load a region only when needed by active players or scheduled policy. Flush:

1. stop accepting writes for region;
2. drain in-flight operations;
3. commit durable state transaction;
4. evict runtime state;

Unload must be atomic relative to entity/container/building operations.

## Entity activation

Three levels:

- persisted/offline;
- loaded but inactive;
- active/simulated.

Only nearby or policy-required regions should activate significant simulation.

## Map and discovery

Represent map metadata and locations separately from live entities. Location discovery and map markers are derived or player-persistent records, not match state.

## Day/night/weather/resource nodes

- day/night: server canonical clock, scheduled/offline policy.
- weather: region/world service; persisted seed/config plus deterministic advance if offline;
- resource nodes: durable depleted state and anchored timers; avoid per-node continuous tick.

## Dynamic world options

Environmental atmosphere and professional art may reuse 2D renderer assets only after streaming and content budget prototypes.

