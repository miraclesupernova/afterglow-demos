#!/usr/bin/env bash
# Tests for setup.sh's refusals: a key of the other mode, and an account that answers in the
# other mode, stop it before it creates anything or writes a config; a publishable key the API
# doesn't know, or another account's, stops it before it writes the config. The answers come
# from a stand-in API on 127.0.0.1 (python3), which records every request it gets.
#
#   scripts/setup_test.sh
set -euo pipefail

here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
work=$(mktemp -d)
server=''
cleanup() {
	[[ -z $server ]] || kill "$server" 2>/dev/null || true
	rm -rf "$work"
}
trap cleanup EXIT

failures=0
# expect NAME WANT_STATUS WANT_TEXT MODE SECRET PUBLISHABLE API
expect() {
	local status=0 err
	err=$(AFTERGLOW_SECRET_KEY=$5 AFTERGLOW_PUBLISHABLE_KEY=$6 \
		"$here/setup.sh" "$4" --api "$7" --out "$work/out.cmake" 2>&1 </dev/null) || status=$?
	if [[ $status == "$2" && $err == *"$3"* && ! -e $work/out.cmake ]]; then
		echo "ok: $1"
	else
		echo "FAIL: $1: exit $status, said: $err"
		failures=$((failures + 1))
	fi
}

# The stand-in API: /v1/account answers in test mode, and the account has an Emberline
# product. A device grant for it is started with agpk_test_good (the account's key); with
# agpk_test_other it answers as for another account's key (404), with anything else as for a
# key it doesn't know (401). The secret key agsk_test_full also finds no policies or editions, may
# create them, and lists two signing keys. Anything else is 404. Each request's method and path go
# to requests.log.
cat >"$work/api.py" <<'EOF'
import http.server, json, sys
log = open(sys.argv[2], "a", buffering=1)
class API(http.server.BaseHTTPRequestHandler):
    def answer(self):
        log.write(f"{self.command} {self.path}\n")
        key = self.headers.get("Authorization", "").removeprefix("Bearer ")
        full = key == "agsk_test_full"
        if full and self.command == "POST":
            body, status = '{"id": "new_x"}', 201
        elif full and self.path == "/v1/signing_keys":
            keys = [{"id": "sgk_a", "public_key": "AAA", "state": "active"}, {"id": "sgk_n", "public_key": "BBB", "state": "next"}]
            body, status = json.dumps({"data": keys}), 200
        elif full and self.path.startswith(("/v1/policies?", "/v1/editions?")):
            body, status = '{"data": [], "has_more": false}', 200
        elif self.path == "/v1/account":
            body, status = json.dumps({"id": "acc_x", "name": "X", "mode": "test", "portal_slug": "x"}), 200
        elif self.path.startswith("/v1/products?"):
            body, status = json.dumps({"data": [{"id": "prd_e", "name": "Emberline"}], "has_more": False}), 200
        elif self.path == "/v1/client/device_grants":
            body, status = {"agpk_test_good": ('{"device_code": "agdg_x"}', 200),
                            "agpk_test_other": ("{}", 404)}.get(key, ("{}", 401))
        elif self.path == "/v1/client/device_grants/cancel" and key == "agpk_test_good":
            body, status = "", 204
        else:
            body, status = "{}", 404
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.end_headers()
        self.wfile.write(body.encode())
    do_GET = do_POST = answer
    def log_message(self, *args):
        pass
http.server.HTTPServer(("127.0.0.1", int(sys.argv[1])), API).serve_forever()
EOF
port=$((20000 + RANDOM % 20000))
python3 -I "$work/api.py" "$port" "$work/requests.log" &
server=$!
for _ in $(seq 50); do
	curl -s -o /dev/null "http://127.0.0.1:$port/" && break
	sleep 0.1
done
api=http://127.0.0.1:$port
: >"$work/requests.log" # the readiness probe's request is not the script's

expect "a test secret key for live is refused" 1 "not a live-mode secret key" \
	live agsk_test_x agpk_live_x "$api"
expect "a test publishable key for live is refused" 1 "not a live-mode publishable key" \
	live agsk_live_x agpk_test_x "$api"
expect "a live secret key for test is refused" 1 "not a test-mode secret key" \
	test agsk_live_x agpk_test_x "$api"
if [[ -s $work/requests.log ]]; then
	echo "FAIL: a refused key still called the API: $(tr '\n' ' ' <"$work/requests.log")"
	failures=$((failures + 1))
fi
expect "an account answering in test mode is refused for live" 1 "answers for test mode, not live" \
	live agsk_live_x agpk_live_x "$api"
if [[ $(cat "$work/requests.log") != "GET /v1/account" ]]; then
	echo "FAIL: the refused account was asked more than who it is: $(tr '\n' ' ' <"$work/requests.log")"
	failures=$((failures + 1))
fi

expect "a publishable key the API doesn't know is refused" 1 "not a publishable key the API knows" \
	test agsk_test_x agpk_test_unknown "$api"
expect "another account's publishable key is refused" 1 "another account" \
	test agsk_test_x agpk_test_other "$api"
: >"$work/requests.log"
# The account's own key passes, and its device grant is cancelled; the stand-in then has no
# policies, so the run stops there, still before the config.
expect "the account's publishable key passes" 1 "GET /v1/policies" test agsk_test_x agpk_test_good "$api"
if ! grep -q "POST /v1/client/device_grants/cancel" "$work/requests.log"; then
	echo "FAIL: the check's device grant was not cancelled: $(tr '\n' ' ' <"$work/requests.log")"
	failures=$((failures + 1))
fi
# A list that failed is no answer: nothing may be created in its place.
if grep -q "POST /v1/policies" "$work/requests.log"; then
	echo "FAIL: a failed list was taken for an empty one, and a policy created"
	failures=$((failures + 1))
fi

# A whole run, to the config: every signing key the API lists goes into it.
full=$work/full.cmake
if AFTERGLOW_SECRET_KEY=agsk_test_full AFTERGLOW_PUBLISHABLE_KEY=agpk_test_good \
	"$here/setup.sh" test --api "$api" --out "$full" 2>"$work/full.log" &&
	grep -qF 'set(AFTERGLOW_DEMOS_SIGNING_KEYS "sgk_a:AAA sgk_n:BBB")' "$full"; then
	echo "ok: a whole run writes the config, with every signing key"
else
	echo "FAIL: a whole run: $(tail -2 "$work/full.log")"
	failures=$((failures + 1))
fi

((failures == 0)) || exit 1
