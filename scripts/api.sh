# shellcheck shell=bash
# The /v1 calls setup.sh makes, sourced by it. The key goes to curl on its standard input
# (-H @-), never in its arguments, so it never shows in `ps`.
#
# Needs: API (the base URL) and SECRET (the key). Sets: STATUS, BODY, REQUEST.

die() {
	echo "setup: $*" >&2
	exit 1
}

# call METHOD PATH [BODY]: the API's answer in BODY, its status in STATUS.
call() {
	REQUEST="$1 $2"
	local args=(-sS --max-time 60 -w '\n%{http_code}' -X "$1" -H @- -H "User-Agent: afterglow-demos-setup")
	[[ -z ${3-} ]] || args+=(-H 'Content-Type: application/json' --data-binary "$3")
	local out
	out=$(printf 'Authorization: Bearer %s\n' "$SECRET" | curl "${args[@]}" "$API$2") ||
		die "$REQUEST: no answer from $API"
	STATUS=${out##*$'\n'} BODY=${out%$'\n'*}
}

# want STATUS: the last call answered STATUS, or the run stops with its body.
want() { [[ $STATUS == "$1" ]] || die "$REQUEST answered $STATUS, want $1: $BODY"; }

field() { jq -r "$1" <<<"$BODY"; }

# list PATH: every object of a list endpoint, one JSON object per line, across its pages.
list() {
	local sep='?' after='' page
	[[ $1 == *'?'* ]] && sep='&'
	while :; do
		call GET "$1${sep}limit=100${after:+&starting_after=$after}" && want 200
		page=$BODY
		jq -c '.data[]' <<<"$page"
		[[ $(jq -r '.has_more' <<<"$page") == true ]] || break
		after=$(jq -r '.data[-1].id' <<<"$page")
	done
}

# find_or_create WHAT LIST_PATH JQ_FILTER CREATE_PATH CREATE_BODY: the ID of the first object
# the filter selects, else of the one created; says which on stderr.
find_or_create() {
	local found
	# Called in $(...), where set -e doesn't reach: a failed list must stop the run here,
	# not read as "none found" and create a duplicate.
	found=$(list "$2" | jq -rs "map(select($3)) | first | .id // empty") || exit 1
	if [[ -n $found ]]; then
		echo "setup: $1: found $found" >&2
		echo "$found"
		return 0
	fi
	call POST "$4" "$5" && want 201
	echo "setup: $1: created $(field .id)" >&2
	field .id
}
