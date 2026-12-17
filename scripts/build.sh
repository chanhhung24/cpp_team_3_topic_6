#!/usr/bin/env bash
# Compile each executable directly with a C++17 compiler, then run the tests.
set -euo pipefail
cd "$(dirname "$0")/.."

compiler="${CXX:-g++}"
flags=(-std=c++17 -Wall -Wextra -Wpedantic -Iinclude)
sources=()
for source in src/*.cpp; do
    if [[ "$source" != "src/main.cpp" ]]; then
        sources+=("$source")
    fi
done
mkdir -p build

echo "Building account demo with $compiler"
"$compiler" "${flags[@]}" "${sources[@]}" examples/accounts_demo.cpp -o build/finance_accounts_demo

if [[ -f src/main.cpp ]]; then
    echo "Building terminal application"
    "$compiler" "${flags[@]}" "${sources[@]}" src/main.cpp -o build/student_finance
else
    echo "Terminal application is not available yet (src/main.cpp is absent)."
fi

for test in tests/*Tests.cpp; do
    name="$(basename "$test" .cpp)"
    echo "Building and running $name"
    "$compiler" "${flags[@]}" "${sources[@]}" "$test" -o "build/$name"
    "./build/$name"
done
