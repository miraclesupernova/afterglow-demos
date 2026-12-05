#!/usr/bin/env bash
# Packages the built demos into installers, one per plugin, in dist/<mode>/ (the mode the build
# was configured with; scripts/dist.sh):
#
#   macOS    "<Name> <version>.pkg": VST3, AU and CLAP into /Library/Audio/Plug-Ins, the
#            Standalone into /Applications. Signed, notarised and stapled when the Apple
#            variables below are set; unsigned otherwise, with a note.
#   Windows  "<Name>-<version>-windows-x64.zip": VST3, CLAP and the Standalone, with where to
#            put them. Signed when the Windows variables below are set; unsigned otherwise.
#   Linux    "<Name>-<version>-linux-x64.tar.gz": VST3, CLAP and the Standalone.
#
# Each installer carries NOTICE.txt (notice(); the .pkg shows it as its licence page): the
# binaries are AGPLv3, as they include JUCE under its open-source licence, with the source at
# the release's tag of afterglow-demos.
#
# A test build's names say so ("<Name> <version> test.pkg", "<Name>-<version>-test-..."). Once
# every plugin is packaged, dist/<mode>/MODE says which mode it holds: release.sh publishes
# nothing else. A build whose binaries carry the other mode's key is refused; one with no key
# (an empty config, BAD_CONFIG) is packaged for trying out, but never stamped.
#
#   scripts/package.sh [BUILD_DIR]   (default build/release; build it Release first)
#
# Signing is all or nothing per platform: a route with some of its variables set stops the
# script, rather than ship something half signed.
# macOS (scripts/package-macos.sh), all three, or none:
#   AFTERGLOW_APPLE_APP_IDENTITY        "Developer ID Application: ..." signs the bundles (the
#                                       Standalone with scripts/Standalone.entitlements)
#   AFTERGLOW_APPLE_INSTALLER_IDENTITY  "Developer ID Installer: ..." signs the .pkg
#   AFTERGLOW_APPLE_NOTARY_PROFILE      a `xcrun notarytool store-credentials` keychain profile:
#                                       notarises and staples the signed .pkg
# Windows (scripts/package-windows.sh), one route, or none: Azure Artifact Signing with
#   AFTERGLOW_WINDOWS_SIGNING_ENDPOINT, _ACCOUNT, _PROFILE and _DLIB (credentials from
#   AZURE_TENANT_ID, AZURE_CLIENT_ID and AZURE_CLIENT_SECRET, or `az login`); or a certificate
#   in the store with AFTERGLOW_WINDOWS_SIGNING_THUMBPRINT and AFTERGLOW_WINDOWS_TIMESTAMP_URL.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
# shellcheck source-path=SCRIPTDIR source=dist.sh
source "$root/scripts/dist.sh"
die() {
	echo "package: $*" >&2
	exit 1
}
build=$(cd "${1:-$root/build/release}" && pwd)
plugins=(Emberline Widefield Longshadow)
version=$(sed -n 's/^project(afterglow_demos VERSION \([0-9.]*\).*/\1/p' "$root/CMakeLists.txt")
[[ -n $version ]] || die "can't read the version from CMakeLists.txt"
mode=$(build_mode "$build")
[[ $mode == test || $mode == live ]] || die "$build has no AFTERGLOW_DEMOS_MODE: configure and build it first"
dist=$root/dist/$mode
unstamped=''

# notice NAME FILE: the licence the installer's binaries are distributed under. They include
# JUCE under its open-source terms, so they are AGPLv3, with the source at the release's tag.
notice() {
	cat >"$2" <<TXT
$1 $version, by Miracle Supernova OÜ

These binaries are distributed under the GNU Affero General Public License, version 3
(AGPLv3): https://www.gnu.org/licenses/agpl-3.0.html. They include JUCE, used under its
open-source licence, the AGPLv3.

The corresponding source is the afterglow-demos repository at this release's tag:
https://github.com/miraclesupernova/afterglow-demos/tree/v$version
That source is under the MIT licence, which the AGPLv3 allows. The binaries also include the
Afterglow JUCE SDK (MIT) and clap-juce-extensions (MIT).

There is no warranty, to the extent the law allows: see the AGPLv3, sections 15 and 16.
TXT
}

# check_binary NAME BINARY: the binary is the mode's build, or a build with no seller.
check_binary() {
	built_for "$2" "$mode" && return 0
	grep -aqE 'agpk_(test|live)_' "$2" && die "$1 in $build carries another mode's key than $mode: rebuild it"
	echo "package: $1 has no publishable key (BAD_CONFIG): packaged to try out, never released" >&2
	unstamped=1
}

# artefacts NAME: the folder of NAME's built formats (single- and multi-config generators).
artefacts() {
	local d dir
	dir=$(tr '[:upper:]' '[:lower:]' <<<"$1")
	for d in "$build/$dir/$1_artefacts/Release" "$build/$dir/$1_artefacts"; do
		[[ -d $d/VST3 ]] && echo "$d" && return 0
	done
	die "no Release build of $1 in $build"
}

# The stamp goes until every plugin is packaged again, once the signing variables pass.
fresh() { mkdir -p "$dist" && rm -f "$dist/MODE"; }
case $(uname -s) in
Darwin)
	# shellcheck source-path=SCRIPTDIR source=package-macos.sh
	source "$root/scripts/package-macos.sh"
	macos_signing
	fresh
	for name in "${plugins[@]}"; do
		from=$(artefacts "$name")
		check_binary "$name" "$from/Standalone/$name.app/Contents/MacOS/$name"
		package_macos "$name" "$from" "$dist/$(installer "$name" "$version" "$mode" macos)"
	done
	;;
MINGW* | MSYS* | CYGWIN*)
	# shellcheck source-path=SCRIPTDIR source=package-windows.sh
	source "$root/scripts/package-windows.sh"
	sign=$(signer) || exit 1
	fresh
	for name in "${plugins[@]}"; do
		from=$(artefacts "$name")
		check_binary "$name" "$from/Standalone/$name.exe"
		package_windows "$name" "$from" "$dist/$(installer "$name" "$version" "$mode" windows)" "$sign"
	done
	;;
Linux)
	fresh
	for name in "${plugins[@]}"; do
		from=$(artefacts "$name") stage=$(mktemp -d)
		check_binary "$name" "$from/Standalone/$name"
		out=$dist/$(installer "$name" "$version" "$mode" linux)
		mkdir -p "$stage/$name"
		cp -R "$from/VST3/$name.vst3" "$from/CLAP/$name.clap" "$from/Standalone/$name" "$stage/$name/"
		notice "$name" "$stage/$name/NOTICE.txt"
		cat >"$stage/$name/INSTALL.txt" <<EOF
$name $version
Copy $name.vst3 into ~/.vst3 and $name.clap into ~/.clap; run $name for the standalone app.
EOF
		tar -C "$stage" -czf "$out" "$name"
		rm -rf "$stage"
		echo "package: $out"
	done
	;;
*)
	die "no packaging for $(uname -s)"
	;;
esac
[[ -n $unstamped ]] || echo "$mode" >"$dist/MODE"
