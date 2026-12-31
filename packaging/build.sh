#!/usr/bin/env bash
# Run from the repository root in an isolated CI checkout.
set -euo pipefail
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON "$@"
cmake --build build -j 3
if ! ctest --test-dir build --output-on-failure; then
    if [[ -f build/interface-test.txt ]]; then
        cat build/interface-test.txt
    fi
    exit 1
fi
version=$(tr -d '\r\n' <build/version.txt)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
if [[ ${GITHUB_REF_TYPE:-} == tag && $GITHUB_REF_NAME != "v$version" ]]; then
    echo "Tag $GITHUB_REF_NAME does not match v$version" >&2
    exit 1
fi
mkdir -p release
