# NETWORKING_DESIGN

## Existing evidence

- `src/application/network/server_adapter.h/.cpp`, `client_adapter.h/.cpp`;
- yojimbo/netcode;
- channels/payload types;
- identity handshake and server keys;
- arena snapshot/full-state and entropy flow in Shooter.

## Separation

Survival should define a new protocol/domain rather than reuse match payload names implicitly. Reuse transport adapters only after an extraction and compatibility review.

## Authority

Server validates:

- authenticated profile/session;
- reachability;
- permissions;
- inventory/container state;
- building placement;
- resource availability;
- operation sequence and idempotency.

Client predicts only permitted feedback and never commits durable state.

## State replication

- authoritative persistent state;
- interest-area dynamic state;
- delta/update for significant changes;
- snapshot/resync for reconnect/desync;
- no unconditional full-world replication.

Bandwith budgets and reliability classes require prototype data.

## Channels/reliability

Define reliable ordered for important state mutations and idempotency acknowledgment; unreliable/sequenced for transient movement/facing/temporary effects, if transport supports it.

Do not claim a channel's exact reliability behavior without source/prototype confirmation.

## Reconnect

- authenticate;
- bind profile;
- invalidate stale operations;
- send resume/snapshot;
- replay only server-confirmed sequence and reject unconfirmed ambiguous operations conservatively;
- preserve a user-visible pending-action state.

## Existing transport and anti-cheat

Existing identity/server-key code is useful evidence, but provider account semantics and persistent profile binding need a separate trust model.

