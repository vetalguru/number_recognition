#!/bin/bash
# Checks the sources with cppcheck. Fails if it finds anything.

set -euo pipefail

cd "$(dirname "$(realpath "$0")")/.."

if ! command -v cppcheck &> /dev/null; then
    echo "ERROR: cppcheck is not installed" >&2
    exit 1
fi

# Qt calls the event handlers of the widgets, GoogleTest calls the tests
cppcheck \
    --enable=warning,style,performance,portability,unusedFunction \
    --inconclusive \
    --std=c++17 \
    --language=c++ \
    --library=qt \
    --library=googletest \
    --suppress=missingIncludeSystem \
    --suppress=useStlAlgorithm \
    --suppress='*:thirdparty/*' \
    --suppress='unusedFunction:gui/src/drawwidget.cpp' \
    --suppress='unusedFunction:tests/*' \
    --suppress='unusedStructMember:tests/*' \
    --inline-suppr \
    --quiet \
    --error-exitcode=1 \
    -I lib -I cmd -I gui -I tests -I thirdparty/logger \
    lib cmd gui tests

echo "cppcheck found nothing"
