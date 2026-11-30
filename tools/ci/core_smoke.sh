#!/usr/bin/env bash
set -euo pipefail

ROOT="${TEST_SRCDIR}/${TEST_WORKSPACE}"
"${ROOT}/core_cli" --smoke-test --samples "${ROOT}/resources/samples"
