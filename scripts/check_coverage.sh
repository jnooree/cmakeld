#!/bin/bash -eu

prj_root="$(dirname "$(dirname "$(realpath "$0")")")"

output_args=()
output=''

while getopts ':-:' opt; do
	case "$opt" in
	-) ;;
	*) exit 1 ;;
	esac

	case "$OPTARG" in
	html)
		output_args=(--html-details)
		output="coverage/html/index.html"
		;;
	json)
		output_args=(--coveralls)
		output="coverage/json/coverage.json"
		;;
	*)
		echo >&2 "Unknown option: --$OPTARG"
		exit 1
		;;
	esac
done

shift $((OPTIND - 1))
build_dir="$(realpath "${1-build}")"

cd "$prj_root"

pushd "$build_dir"
ctest -"j$(nproc)" --output-on-failure
popd

if [[ -n $output ]]; then
	output="$build_dir/$output"
	mkdir -p "$(dirname "$output")"
	output_args+=("$output")
fi
gcovr "${output_args[@]}" "$build_dir"
