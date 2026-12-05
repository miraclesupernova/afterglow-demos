# shellcheck shell=bash
# What package.sh and release.sh agree on about dist/ (both source this): each mode's
# installers go to dist/<mode>/, stamped with the mode in dist/<mode>/MODE, and a test build's
# file names say "test". So a test build is never released as live, nor a live one as test.

# installer NAME VERSION MODE macos|windows|linux: the installer's file name.
installer() {
	local test=''
	[[ $3 == test ]] && test=-test
	case $4 in
	macos) echo "$1 $2${test:+ test}.pkg" ;;
	windows) echo "$1-$2$test-windows-x64.zip" ;;
	linux) echo "$1-$2$test-linux-x64.tar.gz" ;;
	esac
}

# build_mode BUILD_DIR: the mode the build was configured with (from its CMakeCache.txt).
build_mode() {
	sed -n 's/^AFTERGLOW_DEMOS_MODE:[A-Z]*=//p' "$1/CMakeCache.txt" 2>/dev/null
}

# built_for BINARY MODE: the binary carries a publishable key of MODE, and none of the other.
# The key is compiled in, so this holds even when the build folder was reconfigured since.
built_for() {
	local other='live'
	[[ $2 == live ]] && other='test'
	grep -aq "agpk_$2_" "$1" && ! grep -aq "agpk_${other}_" "$1"
}

# dist_mode DIR: the mode stamped in DIR (empty when there is no stamp).
dist_mode() {
	cat "$1/MODE" 2>/dev/null || true
}
