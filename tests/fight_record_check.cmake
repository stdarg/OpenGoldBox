# The fight record's rules, on a short route (TEST_EXE ROUTE, with WORK for the
# records): a fresh search writes the record, a replay of the same route plays
# every winner and leaves the record alone, a stale record is searched again
# and mended, a stale committed record stops the route unless the run renews
# it, and a diagnostic run neither replays nor changes the record.
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(record "${WORK}/record.fights")

# Runs the route against the record, and sets `output` to what it printed and
# `failed` to whether it failed. A diagnostic (ALLOW_LOSS, then its variables)
# may lose a fight, so the route may fail. The caller's own renewal of the
# suite's records is no part of these runs.
function(run_route)
    cmake_parse_arguments(PARSE_ARGV 0 run "ALLOW_LOSS" "" "ENV")
    execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=OPENGOLD_FIGHT_RECORD_RENEW
            "OPENGOLD_FIGHT_RECORD=${record}" ${run_ENV}
            ${TEST_EXE} ${ROUTE}
        OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE status)
    if(NOT status EQUAL 0 AND NOT run_ALLOW_LOSS)
        message(FATAL_ERROR "${ROUTE} failed (${status}):\n${out}${err}")
    endif()
    set(output "${out}" PARENT_SCOPE)
    if(status EQUAL 0)
        set(failed FALSE PARENT_SCOPE)
    else()
        set(failed TRUE PARENT_SCOPE)
    endif()
endfunction()

function(expect_replayed replayed chosen where)
    if(NOT output MATCHES "Fight record: ${replayed} of ${chosen} fights replayed")
        message(FATAL_ERROR "${where}: expected ${replayed} of ${chosen} fights replayed:\n${output}")
    endif()
endfunction()

function(expect_record_unchanged before where)
    file(READ "${record}" after)
    if(NOT after STREQUAL before)
        message(FATAL_ERROR "${where} changed the record:\n${before}\n--- now:\n${after}")
    endif()
endfunction()

# A fresh search plays every try and writes the record.
run_route()
if(NOT output MATCHES "Fight record: 0 of ([0-9]+) fights replayed")
    message(FATAL_ERROR "A fresh search replays nothing:\n${output}")
endif()
set(fights "${CMAKE_MATCH_1}")
if(fights LESS 1 OR NOT EXISTS "${record}")
    message(FATAL_ERROR "A fresh search of ${fights} fights writes the record")
endif()
file(READ "${record}" kept)

# The same route again replays every winner and leaves the record alone.
run_route()
expect_replayed(${fights} ${fights} "A replay")
expect_record_unchanged("${kept}" "A replay")

# A record that is missing starts from the committed fixture, read only.
file(REMOVE "${record}")
file(WRITE "${WORK}/fixture.fights" "${kept}")
run_route(ENV OPENGOLD_FIGHT_RECORD_SEED=${WORK}/fixture.fights)
expect_replayed(${fights} ${fights} "A run from the fixture")
if(EXISTS "${record}")
    message(FATAL_ERROR "A run that finds nothing new writes no record")
endif()
file(WRITE "${record}" "${kept}")

# A stale record: the first fight's score is not what its try now scores.
string(REGEX REPLACE "^([0-9]+ [0-9]+ )[0-9]+" "\\1999999" stale "${kept}")
file(WRITE "${record}" "${stale}")
run_route()
if(NOT output MATCHES "the fight record is out of date; searching again")
    message(FATAL_ERROR "A stale record is searched again:\n${output}")
endif()
expect_record_unchanged("${kept}" "Mending a stale record")

# With the committed fixture at hand the route replays it, whatever the build's
# record holds.
file(WRITE "${record}" "${stale}")
run_route(ENV OPENGOLD_FIGHT_RECORD_SEED=${WORK}/fixture.fights)
expect_replayed(${fights} ${fights} "A stale record beside the fixture")

# A run that renews the records mends the stale one from the fixture's winner
# without a search, although the record is the newer file.
run_route(ENV OPENGOLD_FIGHT_RECORD_SEED=${WORK}/fixture.fights OPENGOLD_FIGHT_RECORD_RENEW=1)
expect_replayed(${fights} ${fights} "Renewing a stale record beside the fixture")
expect_record_unchanged("${kept}" "Mending a stale record from the fixture")

# A stale committed fixture stops the route at its first fight instead of
# searching, and the build's record is no way around it.
file(WRITE "${WORK}/stale-fixture.fights" "${stale}")
run_route(ALLOW_LOSS ENV OPENGOLD_FIGHT_RECORD_SEED=${WORK}/stale-fixture.fights)
if(NOT failed OR NOT output MATCHES "Fight 1 does not replay from the committed fight record" OR
        output MATCHES "searching again")
    message(FATAL_ERROR "A stale committed record stops the route:\n${output}")
endif()
expect_record_unchanged("${kept}" "A stopped route")

# Renewing searches that fight again and writes the build's record, which is
# then copied over the committed one.
file(REMOVE "${record}")
run_route(ENV OPENGOLD_FIGHT_RECORD_SEED=${WORK}/stale-fixture.fights OPENGOLD_FIGHT_RECORD_RENEW=1)
if(NOT output MATCHES "the fight record is out of date; searching again")
    message(FATAL_ERROR "Renewing a stale committed record searches again:\n${output}")
endif()
expect_record_unchanged("${kept}" "Renewing a stale committed record")

# A record whose fight played out differently: the score and try are right and
# the fingerprint of the play is not, as when a rules change leaves the score
# alone and the party in another state.
string(REGEX REPLACE "^([0-9]+ [0-9]+ [0-9]+ )[0-9]+" "\\11" outdated "${kept}")
if(outdated STREQUAL kept)
    message(FATAL_ERROR "The record holds a fingerprint to outdate:\n${kept}")
endif()
file(WRITE "${record}" "${outdated}")
run_route()
if(NOT output MATCHES "the fight record is out of date; searching again")
    message(FATAL_ERROR "A record whose play differs is searched again:\n${output}")
endif()
expect_record_unchanged("${kept}" "Mending an outdated play")

# A record made before fingerprints (three columns) is replayed where its
# score still holds, and written with the fingerprints.
string(REGEX REPLACE " [0-9]+\n" "\n" old_format "${kept}")
file(WRITE "${record}" "${old_format}")
run_route()
expect_replayed(${fights} ${fights} "A record without fingerprints")
expect_record_unchanged("${kept}" "Mending a record without fingerprints")

# One whose first score is stale as well is searched again, and mended.
string(REGEX REPLACE "^([0-9]+ [0-9]+ )[0-9]+" "\\1999999" old_stale "${old_format}")
file(WRITE "${record}" "${old_stale}")
run_route()
if(NOT output MATCHES "the fight record is out of date; searching again")
    message(FATAL_ERROR "A stale record without fingerprints is searched again:\n${output}")
endif()
expect_record_unchanged("${kept}" "Mending a stale record without fingerprints")

# Diagnostics play their own tries: one losing try is forced, and the record
# stays as it was, so the next ordinary run replays the winners.
run_route(ALLOW_LOSS ENV OPENGOLD_FIGHT_TRIES=1 OPENGOLD_FIGHT_KEEP=1)
expect_record_unchanged("${kept}" "A forced attempt")
run_route(ALLOW_LOSS ENV OPENGOLD_FIGHT_TACTIC=1 OPENGOLD_FIGHT_TRIES=1)
expect_record_unchanged("${kept}" "A forced tactic")
run_route()
expect_replayed(${fights} ${fights} "The run after a forced attempt")
message(STATUS "Fight record checks passed")
