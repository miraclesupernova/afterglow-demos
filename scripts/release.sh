#!/usr/bin/env bash
# Publishes dist/<mode>/'s installers as each demo's release on Afterglow, with the afterglow
# CLI, so customers whose licences cover it download it from the portal and running plugins are
# offered the update.
#
#   scripts/release.sh test|live
#
# One release per plugin, at the version and release date in CMakeLists.txt, holding whichever
# of its installers dist/<mode>/ has (named as scripts/dist.sh says): the macOS .pkg, the
# Windows zip (windows/x64), the Linux tarball (linux/x64). A release missing a platform stays
# a draft; run again once dist/<mode>/ has them all, and the CLI keeps what it uploaded and
# publishes. dist/<mode>/MODE must name the mode asked for: package.sh writes it once every
# plugin of a build of that mode is packaged, so another mode's binaries are never published.
#
#   AFTERGLOW_API_KEY      a secret key of that mode, or a restricted key with releases:read
#                          and releases:write
#                          (read by the CLI; never put it on a command line)
#   AFTERGLOW_CLI          the afterglow CLI to run (default: afterglow on the PATH)
#   AFTERGLOW_DEMOS_CONFIG the config holding the product IDs (default: config/<mode>.cmake);
#                          its API is the one released to, unless AFTERGLOW_API_URL is set
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
# shellcheck source-path=SCRIPTDIR source=dist.sh
source "$root/scripts/dist.sh"
mode=${1-}
[[ $mode == test || $mode == live ]] || {
	echo "usage: $0 test|live" >&2
	exit 2
}
die() {
	echo "release: $*" >&2
	exit 1
}
config=${AFTERGLOW_DEMOS_CONFIG:-$root/config/$mode.cmake}
cli=${AFTERGLOW_CLI:-afterglow}
[[ -n ${AFTERGLOW_API_KEY-} ]] || die "AFTERGLOW_API_KEY is not set"
[[ $AFTERGLOW_API_KEY == agsk_"${mode}"_* || $AFTERGLOW_API_KEY == agrk_"${mode}"_* ]] ||
	die "AFTERGLOW_API_KEY is not a $mode-mode secret or restricted key"

# value NAME: a set(NAME "...") value from the config.
value() { sed -n "s/^set($1 \"\(.*\)\")\$/\1/p" "$config"; }
setting() { sed -n "s/^$1(afterglow_demos VERSION \([0-9.]*\).*/\1/p;s/^set($1 \"\(.*\)\")\$/\1/p" "$root/CMakeLists.txt"; }

version=$(setting project)
date=$(setting AFTERGLOW_DEMOS_RELEASE_DATE)
[[ -n $version && -n $date ]] || die "can't read the version and release date from CMakeLists.txt"
[[ $(value AFTERGLOW_DEMOS_KEY) == agpk_"${mode}"_* ]] || die "$config is not a $mode-mode config: run scripts/setup.sh $mode"
export AFTERGLOW_API_URL=${AFTERGLOW_API_URL:-$(value AFTERGLOW_DEMOS_API)}
dist=$root/dist/$mode
stamped=$(dist_mode "$dist")
[[ -n $stamped ]] || die "dist/$mode has no MODE stamp: package a $mode build with scripts/package.sh"
[[ $stamped == "$mode" ]] || die "dist/$mode holds a $stamped build, not $mode: package a $mode build again"

for name in Emberline Widefield Longshadow; do
	upper=$(tr '[:lower:]' '[:upper:]' <<<"$name")
	product=$(value "AFTERGLOW_DEMOS_${upper}_PRODUCT")
	[[ $product == prd_* ]] || die "$config has no product for $name"
	files=() missing=()
	f=$dist/$(installer "$name" "$version" "$mode" macos)
	if [[ -f $f ]]; then files+=("$f"); else missing+=(macOS); fi
	f=$dist/$(installer "$name" "$version" "$mode" windows)
	if [[ -f $f ]]; then files+=("$f@windows/x64"); else missing+=(Windows); fi
	f=$dist/$(installer "$name" "$version" "$mode" linux)
	if [[ -f $f ]]; then files+=("$f@linux/x64"); else missing+=(Linux); fi
	((${#files[@]} > 0)) || die "dist/$mode has no installer of $name $version: run scripts/package.sh"
	draft=()
	if ((${#missing[@]} > 0)); then
		draft=(--draft)
		list=$(printf '%s, ' "${missing[@]}")
		echo "release: $name $version: no installer yet for ${list%, }, so it stays a draft" >&2
	fi
	"$cli" release publish --product "$product" --version "$version" --date "$date" \
		${draft[@]+"${draft[@]}"} "${files[@]}"
done
