# PERFORMANCE_BUDGET

## No fixed capacity claims

No fixed player/entity capacity is claimed without benchmarks. All numbers below are gates/placeholders, not guarantees.

## Initial measurable budgets

### Server

- tick-frame hard budget: to be selected after offline benchmark; 60 Hz/30 Hz candidate must be measured.
- 95th-percentile tick overrun: < 5% of measured frame budget in target scenario.
- database operation: no unbounded call in tick; batch/async policy measured.
- memory: set from hardware baseline; no known repository baseline.
- persistence: bounded flush latency and dirty-region queue; targets derived in prototype.

### Network

- initial snapshot within a prototype-defined timeout;
- interest state and transient traffic measured per player;
- packet loss 5/10/20% degradation test;
- reconnect/resume bounded and no full-world assumption.

### Client

- target 60 FPS on representative lower-end hardware, not guaranteed;
- frame-time/renderer draw-call budgets measured per scene;
- texture/RAM/CPU budget approved per platform;
- streaming load stalls measured.

### Database

- important operation p95/p99;
- transaction throughput;
- WAL/checkpoint impact;
- crash recovery time;
- backup/restore time.

## Testing methodology

1. instrument server tick, persistence, network, region load and DB separately.
2. headless synthetic population and real clients.
3. 0/5/10/20% packet loss and latency profiles.
4. disconnect/crash/restart soak.
5. 30/60 minute resource/weather/decay policy soak.
6. low-end GPU/CPU profiles.
7. 24-hour test for clock/offline and database growth.

## Lower-end hardware

No unsupported claims. Define minimum/recommended machines only after reproducible benchmark records.
