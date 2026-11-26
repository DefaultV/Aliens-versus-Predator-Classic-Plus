#!/usr/bin/env bash
# Build the web version of AvP into build-web/.
#
# Usage: ./build-web.sh [--test] [--serve] [data-folder]
#   --test         also run the relay and engine session tests
#   --serve        start the game + multiplayer server afterwards (Ctrl+C stops it);
#                  set SERVE_ADDRESS=0.0.0.0 to allow LAN players
#   data-folder    folder with the game data (fastfile/, avp_rifs/, ...); default: web-multiplayer
#
# Emscripten is found through $EMCC (path to emcc.py), then /usr/lib/emscripten,
# then an emcc on the PATH.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$root"

run_tests=0
serve=0
data="web-multiplayer"
for arg in "$@"; do
	case "$arg" in
		--test) run_tests=1 ;;
		--serve) serve=1 ;;
		-h|--help) sed -n '2,10p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
		-*) echo "Unknown option: $arg" >&2; exit 1 ;;
		*) data="$arg" ;;
	esac
done

# Find emcc.py
emcc="${EMCC:-}"
if [[ -z "$emcc" && -f /usr/lib/emscripten/emcc.py ]]; then
	emcc=/usr/lib/emscripten/emcc.py
fi
if [[ -z "$emcc" ]] && command -v emcc >/dev/null; then
	emcc="$(dirname "$(readlink -f "$(command -v emcc)")")/emcc.py"
fi
if [[ -z "$emcc" || ! -f "$emcc" ]]; then
	echo "Emscripten not found. Install it or set EMCC=/path/to/emcc.py" >&2
	exit 1
fi

if [[ ! -f "$data/fastfile/ffinfo.txt" ]]; then
	echo "No game data in '$data' (expected $data/fastfile/ffinfo.txt)" >&2
	exit 1
fi

echo "== Building with $emcc"
python3 web-multiplayer/build-game.py --emcc "$emcc" "$data"

if (( run_tests )); then
	echo "== Relay test"
	node web-multiplayer/smoke-test.js
	echo "== Engine session test"
	log="$(mktemp)"
	if ! EMCC="$emcc" python3 web-multiplayer/test-engine.py >"$log" 2>&1; then
		cat "$log" >&2
		rm -f "$log"
		echo "Engine session test failed" >&2
		exit 1
	fi
	grep -E "PASS" "$log" || true
	rm -f "$log"
fi

if (( serve )); then
	# one server for the game and the relay; prefers Bun, falls back to Node
	runtime="$(command -v bun || command -v node)"
	echo "== Starting the server with $(basename "$runtime")"
	exec "$runtime" web-multiplayer/serve.js "${SERVE_ADDRESS:-127.0.0.1}"
fi
