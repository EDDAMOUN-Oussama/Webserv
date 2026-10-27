#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
"${CXX:-c++}" -Wall -Wextra -Werror -std=c++98 -Iinclude \
    tests/contract_tests.cpp \
    src/config/Router.cpp src/http/HttpResponse.cpp src/core/EventLoop.cpp \
    -o build/contract_tests
./build/contract_tests
echo "Shared contract tests: OK"
