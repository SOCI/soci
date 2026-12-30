#!/usr/bin/env bash
# Builds SOCI PostgreSQL backend in CI builds
#
# Copyright (c) 2013 Mateusz Loskot <mateusz@loskot.net>
#
source ${SOCI_SOURCE_DIR}/scripts/ci/common.sh

# CMake doesn't know about PostgreSQL 18, used by macOS CI builds, by default and
# wouldn't find it in the versioned directories used by Homebrew without this.
cmake ${SOCI_DEFAULT_CMAKE_OPTIONS} \
    -DPostgreSQL_ADDITIONAL_VERSIONS=18 \
    -DSOCI_POSTGRESQL=ON \
    -DSOCI_POSTGRESQL_TEST_CONNSTR:STRING="dbname=soci_test user=postgres" \
    ..

run_make
