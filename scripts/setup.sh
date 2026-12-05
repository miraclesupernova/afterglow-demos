#!/usr/bin/env bash
# Sets up the seller side of the demos in an Afterglow account, and writes the public config the
# plugins are built with.
#
#   scripts/setup.sh test|live [--api URL] [--out FILE]
#
# In the account of the key given, in its mode, it finds or creates (so it can run again):
#   Emberline   product, a node-locked perpetual policy (2 computers, offline files), a 14-day
#               trial policy, and an edition sold once (buy link code "emberline")
#   Widefield   product, a floating policy (3 seats, 7 days' borrowing), an edition ("widefield")
#   Longshadow  product, a node-locked perpetual policy, and a monthly subscription edition with
#               rent-to-own after 12 payments ("longshadow")
# then writes config/<mode>.cmake: the account, the product IDs, the publishable key, the
# signing keys and the buy links. All of it is public; commit it.
#
# Keys, from the account's Developers page in that mode:
#   AFTERGLOW_SECRET_KEY       agsk_<mode>_...: used only here. Asked for without echo when
#                              unset; never put it on a command line
#   AFTERGLOW_PUBLISHABLE_KEY  agpk_<mode>_...: built into the plugins; asked for when unset.
#                              Checked against the account before the config is written
#
# --api: another API than https://api.afterglow.audio; its config needs --out, so it never
# replaces the committed one. Exit codes: 0 done, 1 a call failed or a key was refused, 2 usage.
set -euo pipefail

here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
production=https://api.afterglow.audio
# shellcheck source-path=SCRIPTDIR source=api.sh
source "$here/api.sh"

usage() {
	echo "usage: $0 test|live [--api URL] [--out FILE]" >&2
	exit 2
}

mode=${1-}
[[ $mode == test || $mode == live ]] || usage
shift
API=$production out=''
while (($#)); do
	case $1 in
	--api) API=${2:?--api needs a URL} && shift 2 ;;
	--out) out=${2:?--out needs a file} && shift 2 ;;
	*) usage ;;
	esac
done
API=${API%/}
if [[ -z $out ]]; then
	[[ $API == "$production" ]] || die "a config for $API is not the committed one: pass --out FILE"
	out=$here/../config/$mode.cmake
fi

# ask VAR PROMPT [silent]: VAR from the environment, else from the terminal.
ask() {
	[[ -n ${!1-} ]] && return 0
	[[ -t 0 ]] || die "$1 is not set (and there is no terminal to ask on)"
	local value
	if [[ ${3-} == silent ]]; then
		read -rsp "$2: " value
		echo >&2
	else
		read -rp "$2: " value
	fi
	printf -v "$1" '%s' "$value"
}

ask AFTERGLOW_SECRET_KEY "The account's $mode secret key (agsk_${mode}_..., not echoed)" silent
ask AFTERGLOW_PUBLISHABLE_KEY "The account's $mode publishable key (agpk_${mode}_...)"
SECRET=$AFTERGLOW_SECRET_KEY
publishable=$AFTERGLOW_PUBLISHABLE_KEY
# A key of the other mode would set up the other mode's catalogue: refuse it before any call.
[[ $SECRET == agsk_"${mode}"_* ]] || die "AFTERGLOW_SECRET_KEY is not a $mode-mode secret key (agsk_${mode}_...)"
[[ $publishable == agpk_"${mode}"_* ]] || die "AFTERGLOW_PUBLISHABLE_KEY is not a $mode-mode publishable key (agpk_${mode}_...)"

call GET /v1/account && want 200
account=$(field .id) slug=$(field .portal_slug)
[[ $(field .mode) == "$mode" ]] || die "the secret key answers for $(field .mode) mode, not $mode"
echo "setup: account $account ($(field .name)), $mode mode, at $API" >&2

# product NAME: its ID.
product() {
	find_or_create "product $1" /v1/products ".name == \"$1\"" /v1/products "$(jq -nc --arg n "$1" '{name: $n}')"
}

# policy PRODUCT NAME FILTER BODY: a policy of the product, found by name (or by FILTER).
policy() {
	local body
	body=$(jq -c --arg p "$1" --arg n "$2" '. + {product_id: $p, name: $n}' <<<"$4")
	find_or_create "policy $2" "/v1/policies?product_id=$1" "$3" /v1/policies "$body"
}

# edition PRODUCT POLICY NAME CODE EXTRA: an edition, found by its buy-link code.
edition() {
	local body
	body=$(jq -c --arg p "$1" --arg l "$2" --arg n "$3" --arg c "$4" \
		'. + {product_id: $p, policy_id: $l, name: $n, code: $c}' <<<"$5")
	find_or_create "edition $4" "/v1/editions?product_id=$1" ".code == \"$4\"" /v1/editions "$body"
}

# check_publishable PRODUCT: the publishable key is this account's, in this mode, before it goes
# into the config: only such a key can start a device grant (an activation by account) for the
# account's product. The grant is cancelled at once; nobody ever sees its code.
check_publishable() {
	local SECRET=$publishable device=agd1_demos_setup_check code
	call POST /v1/client/device_grants "$(jq -nc --arg p "$1" --arg d "$device" '{product_id: $p, device_id: $d}')"
	case $STATUS in
	200) ;;
	401) die "AFTERGLOW_PUBLISHABLE_KEY is not a publishable key the API knows: copy it from the $mode Developers page" ;;
	404) die "AFTERGLOW_PUBLISHABLE_KEY belongs to another account than the secret key: use the same account's keys" ;;
	*) want 200 ;;
	esac
	code=$(field .device_code)
	call POST /v1/client/device_grants/cancel \
		"$(jq -nc --arg p "$1" --arg d "$device" --arg c "$code" '{product_id: $p, device_id: $d, device_code: $c}')" &&
		want 204
}

prices() { jq -nc --argjson eur "$1" --argjson usd "$2" --argjson gbp "$3" \
	'[{currency: "EUR", amount: $eur}, {currency: "USD", amount: $usd}, {currency: "GBP", amount: $gbp}]'; }

emberline=$(product Emberline)
check_publishable "$emberline"
ember_policy=$(policy "$emberline" "Emberline" '.name == "Emberline" and (.trial | not)' \
	'{"license_type":"node_locked","max_activations":2,"offline_file_seconds":2592000}')
# One trial policy per product: any the product has is the trial.
policy "$emberline" "Emberline trial" '.trial' \
	'{"license_type":"node_locked","max_activations":1,"trial":true,"duration_seconds":1209600}' >/dev/null
edition "$emberline" "$ember_policy" "Emberline" emberline "{\"prices\":$(prices 2900 2900 2500)}" >/dev/null

widefield=$(product Widefield)
wide_policy=$(policy "$widefield" "Widefield studio" '.name == "Widefield studio"' \
	'{"license_type":"floating","max_activations":3,"lease_ttl_seconds":900,"max_borrow_seconds":604800}')
edition "$widefield" "$wide_policy" "Widefield studio (3 seats)" widefield "{\"prices\":$(prices 4900 4900 4300)}" >/dev/null

longshadow=$(product Longshadow)
long_policy=$(policy "$longshadow" "Longshadow" '.name == "Longshadow"' \
	'{"license_type":"node_locked","max_activations":2}')
edition "$longshadow" "$long_policy" "Longshadow monthly" longshadow \
	"{\"prices\":$(prices 500 500 450),\"subscription\":{\"interval\":\"month\",\"grace_days\":3,\"rent_to_own_payments\":12}}" >/dev/null

# Every signing key listed, as a plugin build embeds them.
call GET /v1/signing_keys && want 200
keys=$(field '[.keys[] | "\(.id):\(.public_key)"] | join(" ")')
[[ -n $keys ]] || die "the account lists no signing key"

# The checkout and the portal sit beside the API: api.X gives checkout.X and portal.X.
host=${API#*://} scheme=${API%%://*}
domain=${host#api.}
test_path='' portal_mode=''
[[ $mode == test ]] && test_path=/test portal_mode=.test
checkout="$scheme://checkout.$domain/$slug$test_path"
portal="$scheme://$slug$portal_mode.portal.$domain"

mkdir -p "$(dirname "$out")"
tmp=$(mktemp "$out.XXXXXX")
trap 'rm -f "$tmp"' EXIT
cat >"$tmp" <<EOF
# The demos' public config for $mode mode, written by scripts/setup.sh $mode. Every value here is
# public: it is built into the plugins.
set(AFTERGLOW_DEMOS_API "$API")
set(AFTERGLOW_DEMOS_ACCOUNT "$account")
set(AFTERGLOW_DEMOS_KEY "$publishable")
set(AFTERGLOW_DEMOS_SIGNING_KEYS "$keys")
set(AFTERGLOW_DEMOS_PORTAL "$portal")
set(AFTERGLOW_DEMOS_EMBERLINE_PRODUCT "$emberline")
set(AFTERGLOW_DEMOS_EMBERLINE_BUY "$checkout/emberline")
set(AFTERGLOW_DEMOS_WIDEFIELD_PRODUCT "$widefield")
set(AFTERGLOW_DEMOS_WIDEFIELD_BUY "$checkout/widefield")
set(AFTERGLOW_DEMOS_LONGSHADOW_PRODUCT "$longshadow")
set(AFTERGLOW_DEMOS_LONGSHADOW_BUY "$checkout/longshadow")
EOF
mv "$tmp" "$out"
echo "setup: wrote $out" >&2
