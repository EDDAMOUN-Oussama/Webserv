#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
SOURCES=(
    src/config/ConfigLexer.cpp
    src/config/ConfigParser.cpp
    src/config/ConfigSyntaxParser.cpp
    src/config/ConfigSyntaxParserServer.cpp
    src/config/ConfigSyntaxParserLocation.cpp
    src/config/ConfigSyntaxParserValidation.cpp
    src/config/ListenEndpoint.cpp
    src/shared/ConfigTypes.cpp
)
CXX="${CXX:-c++}"
"$CXX" -Wall -Wextra -Werror -std=c++98 -Iinclude \
    "${SOURCES[@]}" tests/config/test_parser.cpp \
    -o /tmp/webserv_config_parser_unit_test
/tmp/webserv_config_parser_unit_test
"$CXX" -Wall -Wextra -Werror -std=c++98 -Iinclude \
    "${SOURCES[@]}" tests/config/test_default_config.cpp \
    -o /tmp/webserv_config_parser_default_test
/tmp/webserv_config_parser_default_test
