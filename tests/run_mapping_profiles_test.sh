#!/usr/bin/env bash
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
cd "$repo/projects"
make PLATFORM=X64 -j2
cd "$repo"
test_dir=$(mktemp -d /tmp/lgpt-mapping-test.XXXXXX)
trap 'rm -rf "$test_dir"' EXIT
objects=()
for object in projects/buildX64/*.o; do
    case "$object" in
        */LINUXMain.o) ;;
        *) objects+=("$object") ;;
    esac
done
g++ -std=gnu++03 -g -Wall -DPLATFORM_X64 -D_64BIT -DSDL2 \
    -Isources tests/mapping_profiles_test.cpp "${objects[@]}" \
    -lSDL2 -lasound -ljack -o "$test_dir/mapping_profiles_test"
"$test_dir/mapping_profiles_test" "$test_dir/mapping.xml"
