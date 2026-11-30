#!/usr/bin/env bash
set -euo pipefail

ROOT="${TEST_SRCDIR}/${TEST_WORKSPACE}"
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"
"${ROOT}/embedded_design_tool" --smoke-test
