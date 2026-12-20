# TECHNICAL_RISK_REGISTER

| ID | Risk | Likelihood | Impact | Evidence/mitigation |
|---|---|---|---|---|
| R1 | Match/server coupling prevents independent process | Medium/high | High | `work.cpp`, `server_setup`, setup variants. Prototype independent target before integration. |
| R2 | No C++ DB dependency or persistence model | High | High | CMake/source search. Persistence prototype and final DB selection required. |
| R3 | Full world cannot fit existing state/network model | Medium | High | Arena/intercosm oriented. Region prototype first. |
| R4 | Snapshot/reconnect assumptions duplicate/loss | Medium/high | High | Existing match session; idempotency and operation seq required. |
| R5 | Chunk/region size arbitrary and inefficient | High | High | No evidence; benchmark candidates. |
| R6 | Far coordinates/float precision | Unknown | High | Existing `vec2`/physics not measured for far world. Prototype. |
| R7 | Renderer cannot stream large Survival worlds | Unknown | High | Renderer command/atlas/FBO exists, streaming policy unverified. Prototype. |
| R8 | Persistence hot-loop hurts tick | Medium | High | Keep DB outside tick or bounded batch; benchmark. |
| R9 | Migration/backup unrecoverable | Medium | High | No C++ DB migrations verified; restore drills. |
| R10 | Shooter regression/shared dependency | Medium | High | Isolation target and regression gates. |
| R11 | Authentication/profile trust incorrect | Unknown | High | Existing identity/session concepts; security review and threat model required. |
| R12 | Offline elapsed-time exploit/capacity | Medium/high | High | UTC/monotonic policy, bounded catch-up, deterministic tests. |
| R13 | Capacity promises unsupported | High | Medium/high | no benchmarks; no fixed capacity until measured. |

## Major unknowns

- exact repository test/CI workflow;
- database target/deployment;
- final world coordinate format;
- region/chunk scale;
- existing transport extraction effort;
- low-end hardware baseline;
- existing renderer weather/shadow capabilities.
