# shellcheck shell=bash
# shellcheck disable=SC2154 # version and root are package.sh's
# The macOS installer for one demo (package.sh sources this): sign the bundles with the hardened
# runtime, build a .pkg that installs every format system-wide, sign it, notarise it, staple it.
# Signed only when all three Apple variables are set (package.sh lists them).

# macos_signing: the Apple variables are all set, or none is; anything between stops here,
# before anything is built, rather than ship a signed installer around unsigned plug-ins.
macos_signing() {
	local v set=() unset=()
	for v in AFTERGLOW_APPLE_APP_IDENTITY AFTERGLOW_APPLE_INSTALLER_IDENTITY AFTERGLOW_APPLE_NOTARY_PROFILE; do
		if [[ -n ${!v-} ]]; then set+=("$v"); else unset+=("$v"); fi
	done
	if ((${#set[@]} == 0)); then
		echo "package: not signing (no AFTERGLOW_APPLE_* variable set): Gatekeeper will warn" >&2
	elif ((${#unset[@]} > 0)); then
		die "macOS signing needs all three Apple variables; missing: ${unset[*]}"
	fi
}

# signing: whether macos_signing found the variables set.
signing() { [[ -n ${AFTERGLOW_APPLE_APP_IDENTITY-} ]]; }

# sign_bundle PATH: Developer ID, hardened runtime, a secure timestamp. The Standalone also gets
# the audio-input entitlement (Standalone.entitlements), without which the hardened runtime
# gives it silence; the plug-ins run under their host's entitlements, so they take none.
sign_bundle() {
	local entitlements=()
	[[ $1 == *.app ]] && entitlements=(--entitlements "$root/scripts/Standalone.entitlements")
	codesign --force --timestamp --options runtime ${entitlements[@]+"${entitlements[@]}"} \
		--sign "$AFTERGLOW_APPLE_APP_IDENTITY" "$1"
	codesign --verify --strict "$1"
	if [[ $1 == *.app ]] && ! codesign -d --entitlements - --xml "$1" 2>/dev/null | grep -q audio-input; then
		die "$1 was signed without the audio-input entitlement"
	fi
}

# component BUNDLE LOCATION ID OUT: a component package installing BUNDLE into LOCATION.
# Not relocatable: an older copy elsewhere on disk must not take the update instead.
component() {
	local stage plist
	stage=$(mktemp -d) plist=$(mktemp)
	cp -R "$1" "$stage/"
	pkgbuild --analyze --root "$stage" "$plist" >/dev/null
	plutil -replace 0.BundleIsRelocatable -bool NO "$plist"
	pkgbuild --quiet --root "$stage" --component-plist "$plist" --install-location "$2" \
		--identifier "$3" --version "$version" "$4"
	rm -rf "$stage" "$plist"
}

# package_macos NAME ARTEFACTS OUT
package_macos() {
	local name=$1 from=$2 out=$3 id work b
	id="audio.afterglow.demos.$(tr '[:upper:]' '[:lower:]' <<<"$name")"
	work=$(mktemp -d)
	cp -R "$from/VST3/$name.vst3" "$from/AU/$name.component" "$from/CLAP/$name.clap" \
		"$from/Standalone/$name.app" "$work/"
	if signing; then
		for b in "$work/$name.vst3" "$work/$name.component" "$work/$name.clap" "$work/$name.app"; do
			sign_bundle "$b"
		done
	fi
	component "$work/$name.vst3" /Library/Audio/Plug-Ins/VST3 "$id.vst3" "$work/vst3.pkg"
	component "$work/$name.component" /Library/Audio/Plug-Ins/Components "$id.au" "$work/au.pkg"
	component "$work/$name.clap" /Library/Audio/Plug-Ins/CLAP "$id.clap" "$work/clap.pkg"
	component "$work/$name.app" /Applications "$id.app" "$work/app.pkg"

	local sign=()
	signing && sign=(--sign "$AFTERGLOW_APPLE_INSTALLER_IDENTITY" --timestamp)
	productbuild --synthesize --package "$work/vst3.pkg" --package "$work/au.pkg" \
		--package "$work/clap.pkg" --package "$work/app.pkg" "$work/distribution.xml" >/dev/null
	# The installer's title, its licence page (notice(), package.sh), and no choice of where to
	# install: plug-ins go where hosts look.
	mkdir -p "$work/resources"
	notice "$name" "$work/resources/NOTICE.txt"
	sed -i '' -e "s#<installer-gui-script minSpecVersion=\"[0-9]*\">#&<title>$name $version</title><license file=\"NOTICE.txt\" mime-type=\"text/plain\"/><domains enable_localSystem=\"true\"/>#" \
		"$work/distribution.xml"
	productbuild --quiet --distribution "$work/distribution.xml" --resources "$work/resources" --package-path "$work" \
		${sign[@]+"${sign[@]}"} "$out"
	rm -rf "$work"

	if signing; then
		xcrun notarytool submit "$out" --keychain-profile "$AFTERGLOW_APPLE_NOTARY_PROFILE" --wait
		xcrun stapler staple "$out"
		spctl --assess --type install --verbose "$out"
	fi
	echo "package: $out"
}
