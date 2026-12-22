# PROMPT 007 — ممیزی networking و مسئولیت‌های client/server

## A. وضعیت

**Partial** — transport/adapters، identity handshake، payload channels، state snapshots و entropy flow ممیزی شد؛ reconnect/resume persistent و interest/region replication برای Survival تأیید نشده است.

این مرحله فقط ممیزی است و کد تغییر نمی‌کند.

## B. هدف و محدوده انجام‌شده

- ممیزی transport/adapters و lifecycle اتصال.
- ممیزی authority و مسئولیت‌های server/client.
- ممیزی snapshots، entropies/payloadها، identity و packet scheduling.
- تفکیک match-oriented reconnect behavior از persistent profile/session required برای Survival.

## C. یافته‌های واقعی با مسیر فایل و نمادها

- `src/application/network/server_adapter.h/.hpp`: adapter server روی yojimbo/netcode، connection events، payload send/receive و handshake metadata.
- `src/application/network/client_adapter.h/.hpp`: adapter client روی yojimbo/netcode، connect/disconnect/advance/send and network info.
- `src/application/network/network_adapters.h/.cpp/.hpp`: `game_connection_config`, yojimbo `Adapter`, message factory و callbackهای connect/disconnect/handshake.
- `src/application/network/game_channel_type.h`: channelهای بازی.
- `src/application/network/network_messages.h`: message/payload definitions.
- `src/application/network/identity_cert.h/.cpp`: cert/session account binding و handshake identity/blob.
- `src/application/setups/server/server_setup.h`: server adapter, per-client state، next session id، tick loop و send intervals.
- `src/application/setups/server/server_setup.cpp:4438-4498`: ارسال public/dynamic vars، full arena snapshot and synced metas.
- `src/application/setups/server/server_setup.cpp:5845-5852`: packet send schedule.
- `src/application/setups/client/client_setup.cpp:1460`, `1625-1696`: incoming payload handling/download/send packets.
- `src/application/setups/client/client_setup.cpp:2313-2330`: local entropy ارسال به server.
- `src/application/setups/client/client_setup.h`: `default_inv_tickrate = 1/60.0`, simulation receive/prediction structs.
- `src/application/network/simulation_receiver.h/.cpp`: receive/rollback/resync simulation infrastructure.

Capabilities تأییدشده:

1. authoritative server/client setup split.
2. yojimbo/netcode/UDP و WebRTC switches در architecture.
3. reliable payload channels و payload translation.
4. server key/identity certificate/session handshake concepts.
5. full arena snapshot and solvable state send.
6. client entropy send, server entropy unpack and fixed tick.
7. desync/resync and network statistics.

محدودیت‌ها/UNKNOWNها:

- persistent world reconnect/resume به‌عنوان profile session تأیید نشده.
- interest management/region replication برای world large: UNKNOWN.
- exact reliability semantics هر payload channel: source/protocol implementation و prototype می‌خواهد.
- bandwidth budgets برای Survival: Not measured.
- stale/replayed operation semantics: UNKNOWN.
- automatic reconnection policy and session sequence: UNKNOWN.
- DB + network transaction boundary: UNKNOWN.

## D. تصمیم‌های معماری و دلیل

- Survival نباید با payloadهای match و `full_arena_snapshot` جاری به‌عنوان canonical world replication ساخته شود؛ protocol/domain مستقل لازم است.
- Server-side validation باید روی profile/ownership/container/building/resource/sequence اعمال شود؛ client entropy current match architecture proof برای آن نیست.
- transport primitives ممکن است reuse شوند، اما protocol extraction/adapters و handshake trust model جدا بررسی شود.
- persistent identity باید از network `next_session_id` جدا باشد؛ profile identity durability، reconnect grace و stale session policy باید explicit باشد.
- region interest/delta replication پیش از full-world replication باید طراحی شود.

## E. فایل‌های ایجادشده، ویرایش‌شده و حذف‌شده

- ایجادشده: `PROMPT_007_REPORT.md`.
- ویرایش‌شده: هیچ فایل.
- حذف‌شده: هیچ فایل.

## F. دستور Build و خروجی واقعی

هیچ build اجرا نشد؛ read-only audit.

## G. تست‌های خودکار و نتیجه

هیچ تست شبکه یا reconnect اجرا نشد.

## H. تست‌های دستی و نتیجه

- source trace adapters/payload/identity/snapshot انجام شد.
- packet loss, disconnect/reconnect, and live bandwidth تست نشد.

## I. اثر عملکردی

**Not measured** — throughput، packets/player، snapshot size، tick cost و bandwidth در loss/latency scenarios اندازه‌گیری نشده است.

## J. ریسک امنیت و یکپارچگی داده

- identity cert/session concepts useful هستند اما trust boundary persistent profile هنوز مشخص نیست.
- match packet payloadها نباید بدون validation جدید برای persistent mutationها استفاده شوند.
- replay/stale request/operation sequence بدون idempotency ممکن است duplicate/lost state ایجاد کند.
- هیچ secret/credential ثبت نشد.

## K. مشکلات باقی‌مانده و موارد ناشناخته

- reconnect/resume persistent.
- protocol/domain independent.
- interest-area replication.
- operation idempotency.
- network size/rate limits.
- exact reliable/unreliable channel guarantees.
- DB/network transaction boundary.

## L. نتیجه Regression حالت Shooter

هیچ کد تغییری نکرد؛ Shooter network regression اجرا نشد.

## M. Branch و Commit/Checkpoint

- Branch: `main`.
- هیچ source file تغییر نکرد.
- تغییرات کاربر قبلی حفظ شد.
- checkpoint/commit برای prompt 007 ایجاد نشد.

## N. پیشنهاد گام بعد

تا تأیید کاربر، PROMPT 008 شروع نشود. PROMT 008 باید simulation timing و fixed-step/server tick scheduling را ممیزی کند و تفاوت Survival persistent tick/offline policy را مشخص کند.

## O. شواهدی که وضعیت اعلام‌شده را ثابت می‌کند

- adapters, network_adapters و yojimbo/netcode classes.
- identity cert.
- snapshot/full state send in server setup.
- client entropy send in client setup.
- عدم وجود persistent reconnect/region replication proof در sourceهای ممیزی‌شده.
- هیچ source file تغییر نکرد.
