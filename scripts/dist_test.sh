#!/usr/bin/env bash
# Tests for what keeps a wrong build out of a release: the mode in dist/ (dist.sh, release.sh),
# the signing variables all set or none (package-macos.sh, package-windows.sh), and, on macOS,
# the Standalone signed with the audio-input entitlement (signed ad hoc, so no certificate).
#
#   scripts/dist_test.sh
set -euo pipefail

here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
failures=0
pass() { echo "ok: $1"; }
# expect NAME CONDITION...: pass when the command succeeds.
expect() {
	local name=$1
	shift
	if "$@"; then pass "$name"; else fail "$name"; fi
}
fail() {
	echo "FAIL: $1"
	failures=$((failures + 1))
}
# shellcheck source-path=SCRIPTDIR source=dist.sh
source "$here/dist.sh"

# The names: a test build's say so, a live build's don't.
names="$(installer Emberline 1.0.0 test macos)|$(installer Emberline 1.0.0 live windows)|$(installer Emberline 1.0.0 test linux)"
expect "installer names carry a test build's mode" \
	test "$names" == "Emberline 1.0.0 test.pkg|Emberline-1.0.0-windows-x64.zip|Emberline-1.0.0-test-linux-x64.tar.gz"

# A build's mode, from its cache and from the key compiled into its binary.
mkdir -p "$work/build"
echo 'AFTERGLOW_DEMOS_MODE:STRING=live' >"$work/build/CMakeCache.txt"
expect "the build's mode comes from its cache" test "$(build_mode "$work/build")" == live
printf 'code\0agpk_test_abc\0code' >"$work/test.bin"
printf 'code\0agpk_live_abc\0agpk_test_abc' >"$work/both.bin"
if built_for "$work/test.bin" test && ! built_for "$work/test.bin" live && ! built_for "$work/both.bin" live; then
	pass "a binary is the build of the mode whose key it carries, and only that one"
else
	fail "built_for"
fi

# release.sh publishes dist/<mode> only when its stamp names that mode.
cat >"$work/live.cmake" <<'CFG'
set(AFTERGLOW_DEMOS_API "http://127.0.0.1:9")
set(AFTERGLOW_DEMOS_KEY "agpk_live_x")
set(AFTERGLOW_DEMOS_EMBERLINE_PRODUCT "prd_e")
set(AFTERGLOW_DEMOS_WIDEFIELD_PRODUCT "prd_w")
set(AFTERGLOW_DEMOS_LONGSHADOW_PRODUCT "prd_l")
CFG
printf '#!/usr/bin/env bash\nprintf "%%s|" "$@" >>"%s"\necho >>"%s"\n' "$work/cli.log" "$work/cli.log" >"$work/cli"
chmod +x "$work/cli"
# release ROOT: release.sh live, run from a copy of the scripts in ROOT (dist/ is ROOT's).
release() {
	mkdir -p "$1/scripts" && cp "$here/release.sh" "$here/dist.sh" "$1/scripts/" && cp "$here/../CMakeLists.txt" "$1/"
	rm -f "$work/cli.log"
	AFTERGLOW_API_KEY=agsk_live_x AFTERGLOW_CLI=$work/cli AFTERGLOW_DEMOS_CONFIG=$work/live.cmake \
		"$1/scripts/release.sh" live 2>&1
}
version=$(sed -n 's/^project(afterglow_demos VERSION \([0-9.]*\).*/\1/p' "$here/../CMakeLists.txt")
for case in none test live; do
	root=$work/$case && mkdir -p "$root/dist/live"
	for n in Emberline Widefield Longshadow; do
		touch "$root/dist/live/$(installer "$n" "$version" live macos)" "$root/dist/live/$(installer "$n" "$version" test linux)"
	done
	[[ $case == none ]] || echo "$case" >"$root/dist/live/MODE"
	status=0 out=$(release "$root") || status=$?
	if [[ $case == live ]]; then
		if [[ $status == 0 && $(wc -l <"$work/cli.log") -eq 3 ]] && grep -q "Emberline $version.pkg|" "$work/cli.log" && ! grep -q test "$work/cli.log"; then
			pass "a live stamp publishes the live installers, and only those"
		else
			fail "a live stamp: exit $status, $out, $(cat "$work/cli.log" 2>/dev/null)"
		fi
	elif [[ $status == 1 && ! -e $work/cli.log && $out == *"dist/live"* ]]; then
		pass "release.sh live refuses dist/live stamped '$case'"
	else
		fail "release.sh live with stamp '$case': exit $status, $out"
	fi
done

# Signing: all of a route's variables, or none. Each case runs in a subshell with only its
# variables set; die() exits it.
# signing_case NAME WANT(ok|refused) SCRIPT FUNCTION [VAR=VALUE...]
signing_case() {
	local name=$1 want=$2 script=$3 fn=$4 got
	shift 4
	# shellcheck disable=SC2016 # expanded by the inner bash
	got=$(env -i PATH="$PATH" "$@" bash -c 'die() { echo "$*" >&2; exit 1; }; source "$1"; ("$2") >/dev/null 2>&1 && echo ok || echo refused' _ "$here/$script" "$fn")
	if [[ $got == "$want" ]]; then pass "$name"; else fail "$name: $got, want $want"; fi
}
A=AFTERGLOW_APPLE
signing_case "no Apple variable: unsigned" ok package-macos.sh macos_signing
signing_case "all three Apple variables: signed" ok package-macos.sh macos_signing "${A}_APP_IDENTITY=a" "${A}_INSTALLER_IDENTITY=i" "${A}_NOTARY_PROFILE=n"
signing_case "the installer identity alone is refused" refused package-macos.sh macos_signing "${A}_INSTALLER_IDENTITY=i"
signing_case "a notary profile alone is refused" refused package-macos.sh macos_signing "${A}_NOTARY_PROFILE=n"
signing_case "both identities without notarising are refused" refused package-macos.sh macos_signing "${A}_APP_IDENTITY=a" "${A}_INSTALLER_IDENTITY=i"
W=AFTERGLOW_WINDOWS
azure=("${W}_SIGNING_ENDPOINT=e" "${W}_SIGNING_ACCOUNT=a" "${W}_SIGNING_PROFILE=p" "${W}_SIGNING_DLIB=d")
signing_case "no Windows variable: unsigned" ok package-windows.sh signer
signing_case "all four Azure variables: signed" ok package-windows.sh signer "${azure[@]}"
signing_case "three of Azure's four are refused" refused package-windows.sh signer "${azure[@]:0:3}"
signing_case "a thumbprint and a timestamp server: signed" ok package-windows.sh signer "${W}_SIGNING_THUMBPRINT=t" "${W}_TIMESTAMP_URL=u"
signing_case "a thumbprint without a timestamp server is refused" refused package-windows.sh signer "${W}_SIGNING_THUMBPRINT=t"
signing_case "a timestamp server alone is refused" refused package-windows.sh signer "${W}_TIMESTAMP_URL=u"
signing_case "both routes are refused" refused package-windows.sh signer "${azure[@]}" "${W}_SIGNING_THUMBPRINT=t" "${W}_TIMESTAMP_URL=u"

# macOS: the Standalone carries the audio-input entitlement once signed; a plug-in carries none.
if [[ $(uname -s) == Darwin ]]; then
	for b in X.app X.vst3; do
		mkdir -p "$work/$b/Contents/MacOS"
		printf 'int main(void) { return 0; }\n' | cc -x c - -o "$work/$b/Contents/MacOS/X"
	done
	got=$(AFTERGLOW_APPLE_APP_IDENTITY=- root=$here/.. bash -c 'die() { echo "$*" >&2; exit 1; }; source "$1"; sign_bundle "$2/X.app" && sign_bundle "$2/X.vst3"' _ "$here/package-macos.sh" "$work" 2>&1) || true
	if codesign -d --entitlements - --xml "$work/X.app" 2>/dev/null | grep -q audio-input &&
		! codesign -d --entitlements - --xml "$work/X.vst3" 2>/dev/null | grep -q audio-input; then
		pass "the signed Standalone may use the audio input; the plug-in asks for nothing"
	else
		fail "Standalone entitlements: $got"
	fi
fi

((failures == 0)) || exit 1
