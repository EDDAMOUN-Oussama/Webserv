
#!/usr/bin/env bash

set -euo pipefail

# Run from the project root regardless of current directory.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

CXX="${CXX:-c++}"
OUTPUT="build/tests/contract_tests"

mkdir -p build/tests

echo "================================="
echo "Building Webserv contract tests"
echo "================================="

"$CXX" \
    -Wall -Wextra -Werror -std=c++98 \
    -Iinclude \
    tests/contract_tests.cpp \
    src/shared/ConfigTypes.cpp \
    src/shared/CgiTypes.cpp \
    src/shared/RequestOutcome.cpp \
    src/config/Router.cpp \
    src/http/httpRequest.cpp \
    src/http/httpResponse.cpp \
    src/cgi/CgiTaskBuilder.cpp \
    src/cgi/CgiResponseParser.cpp \
    -o "$OUTPUT"

echo "================================="
echo "Running Webserv contract tests"
echo "================================="

"./$OUTPUT"

echo "================================="
echo "Shared contract tests: OK"
echo "================================="
