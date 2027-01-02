#!/usr/bin/env bash
set -uo pipefail

# Six concurrent casual rooms, managed by one dedicated server process.
# The engine assigns ports 54010..54015 and runs real server-side AI bots;
# latency shown in the browser remains measured network ping, never simulated.
: "${MD2_GAME_BIN:=./Hypersomnia}"
export HYPERSOMNIA_PORT=54010
export HYPERSOMNIA_SERVER_INSTANCES=6
# Instance names follow the engine's generated instance labels (casual #1 through #6).
export HYPERSOMNIA_SLOTS=10
export HYPERSOMNIA_BOT_QUOTA=8
export HYPERSOMNIA_BOT_DIFFICULTY=PROGRESSIVE
export HYPERSOMNIA_SERVER_NAME='اتاق ایرانی'
export HYPERSOMNIA_MAP_CYCLE='de_silo,de_cyberaqua,fy_minilab'
export HYPERSOMNIA_MAP_CYCLE_RANDOM=on

trap 'exit 0' INT TERM
while true; do
	"$MD2_GAME_BIN" --dedicated-server --no-router "$@" || status=$?
	printf 'Dedicated room process exited (%s); restarting in 5 seconds.\n' "${status:-0}" >&2
	status=0
	sleep 5
done
