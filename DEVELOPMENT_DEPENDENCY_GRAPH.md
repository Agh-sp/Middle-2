# DEVELOPMENT_DEPENDENCY_GRAPH

## Graph

1. Repository baseline and isolation boundary
   2. Independent Survival target/prototype
   3. Persistence prototype
   4. Identity/auth session prototype
   5. Network transport/protocol prototype
   6. Region/storage prototype
   7. Survival authoritative runtime
   8. Client join/reconnect/state
   9. World systems
   10. Renderer/UI/art integration
   11. backup/migration/deployment
   12. performance/security soak

Dependencies:

- persistence prototype should precede inventory/building implementation;
- identity/session precedes reconnect profile binding;
- protocol precedes durable-operation idempotency;
- region format precedes full world streaming;
- independent target precedes world runtime integration;
- renderer streaming prototype precedes art production target.

