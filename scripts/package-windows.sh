# shellcheck shell=bash
# shellcheck disable=SC2154 # version and dist are package.sh's
# The Windows zip for one demo (package.sh sources this; Git Bash on Windows). Signing is
# optional, but all or nothing: with no signing variables set the binaries ship unsigned, and
# SmartScreen warns; with a route partly set, package.sh stops before anything is packaged.
#
#   Azure Artifact Signing: AFTERGLOW_WINDOWS_SIGNING_ENDPOINT (https://<region>.codesigning.azure.net),
#     AFTERGLOW_WINDOWS_SIGNING_ACCOUNT, AFTERGLOW_WINDOWS_SIGNING_PROFILE and
#     AFTERGLOW_WINDOWS_SIGNING_DLIB (the path to Azure.CodeSigning.Dlib.dll); credentials from
#     AZURE_TENANT_ID, AZURE_CLIENT_ID and AZURE_CLIENT_SECRET, or `az login`.
#   A certificate in the store (a PFX or a hardware token): AFTERGLOW_WINDOWS_SIGNING_THUMBPRINT,
#     timestamped by AFTERGLOW_WINDOWS_TIMESTAMP_URL (the CA's RFC 3161 server).

# sign_azure FILE: signtool with Azure's dlib, timestamped by Microsoft's server.
sign_azure() {
	local metadata
	metadata=$(mktemp --suffix=.json)
	jq -n --arg e "$AFTERGLOW_WINDOWS_SIGNING_ENDPOINT" --arg a "$AFTERGLOW_WINDOWS_SIGNING_ACCOUNT" \
		--arg p "$AFTERGLOW_WINDOWS_SIGNING_PROFILE" \
		'{Endpoint: $e, CodeSigningAccountName: $a, CertificateProfileName: $p}' >"$metadata"
	signtool.exe sign //v //fd SHA256 //tr http://timestamp.acs.microsoft.com //td SHA256 \
		//dlib "$(cygpath -w "$AFTERGLOW_WINDOWS_SIGNING_DLIB")" //dmdf "$(cygpath -w "$metadata")" \
		"$(cygpath -w "$1")"
	rm -f "$metadata"
}

# sign_thumbprint FILE: signtool with a certificate from the store, timestamped by its CA.
sign_thumbprint() {
	signtool.exe sign //v //fd SHA256 //sha1 "$AFTERGLOW_WINDOWS_SIGNING_THUMBPRINT" \
		//tr "$AFTERGLOW_WINDOWS_TIMESTAMP_URL" //td SHA256 "$(cygpath -w "$1")"
}

# signer: the route the environment sets up in full (sign_azure or sign_thumbprint), or
# nothing when no signing variable is set. A route partly set, or both routes, stops here.
signer() {
	local v azure=() missing=()
	for v in AFTERGLOW_WINDOWS_SIGNING_{ENDPOINT,ACCOUNT,PROFILE,DLIB}; do
		if [[ -n ${!v-} ]]; then azure+=("$v"); else missing+=("$v"); fi
	done
	local thumbprint=${AFTERGLOW_WINDOWS_SIGNING_THUMBPRINT-} timestamp=${AFTERGLOW_WINDOWS_TIMESTAMP_URL-}
	if ((${#azure[@]} > 0)) && [[ -n $thumbprint || -n $timestamp ]]; then
		die "both Windows signing routes are set: keep Azure's or the thumbprint's"
	elif ((${#azure[@]} == 4)); then
		echo sign_azure
	elif ((${#azure[@]} > 0)); then
		die "Azure signing needs all four variables; missing: ${missing[*]}"
	elif [[ -n $thumbprint && -n $timestamp ]]; then
		echo sign_thumbprint
	elif [[ -n $thumbprint ]]; then
		die "AFTERGLOW_WINDOWS_SIGNING_THUMBPRINT needs AFTERGLOW_WINDOWS_TIMESTAMP_URL (the CA's timestamp server)"
	elif [[ -n $timestamp ]]; then
		die "AFTERGLOW_WINDOWS_TIMESTAMP_URL is set without AFTERGLOW_WINDOWS_SIGNING_THUMBPRINT"
	else
		echo "package: not signing (no Windows signing variable set): SmartScreen will warn" >&2
	fi
}

# package_windows NAME ARTEFACTS OUT SIGNER (SIGNER from signer(); empty: unsigned)
package_windows() {
	local name=$1 from=$2 out=$3 sign=$4 stage f
	stage=$(mktemp -d)
	mkdir -p "$stage/$name"
	cp -R "$from/VST3/$name.vst3" "$from/CLAP/$name.clap" "$from/Standalone/$name.exe" "$stage/$name/"
	if [[ -n $sign ]]; then
		while IFS= read -r -d '' f; do
			"$sign" "$f"
		done < <(find "$stage/$name" -type f \( -name '*.vst3' -o -name '*.clap' -o -name '*.exe' \) -print0)
	fi
	notice "$name" "$stage/$name/NOTICE.txt"
	cat >"$stage/$name/INSTALL.txt" <<TXT
$name $version
Copy $name.vst3 into C:\\Program Files\\Common Files\\VST3 and $name.clap into
C:\\Program Files\\Common Files\\CLAP. $name.exe is the standalone app.
TXT
	rm -f "$out"
	powershell.exe -NoProfile -Command "Compress-Archive -Path '$(cygpath -w "$stage/$name")' -DestinationPath '$(cygpath -w "$out")'"
	rm -rf "$stage"
	echo "package: $out"
}
