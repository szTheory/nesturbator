cmake_minimum_required(VERSION 3.25)

# 62-03 (TUNE-01, D-05): removing a registered test is a visible, reviewed
# change. The inventory is generated from CTest's own registration, so there is
# no second list to maintain. `check` fails when a committed row is no longer
# registered (a removal), prints an addition as a notice, and fails when the
# live count exceeds CAP. `update` rewrites the sorted inventory and refuses to
# grow past CAP, so a wholesale renewal is not a way around the ratchet.
#
# The inventory header carries `# Cap: <n>`; `check` fails when it disagrees
# with -DCAP when one is passed, so an explicit override cannot disagree with
# the file; without -DCAP the header cap is the only source.
#
#   cmake -DCTEST=$(command -v ctest) -DBUILD=build/ci \
#     -DINVENTORY=tests/cmake/test-inventory.txt -DCAP=807 \
#     -P tests/cmake/test_inventory.cmake                 # MODE defaults to check
#   cmake ... -DMODE=update -P tests/cmake/test_inventory.cmake
#   cmake -DSELFTEST=ON -DWORK=<scratch> -P tests/cmake/test_inventory.cmake

# Registered names from CTest's machine-readable listing, in listing order.
function(live_names json out_names out_error)
  string(JSON count ERROR_VARIABLE err LENGTH "${json}" tests)
  if(err)
    set(${out_error} "cannot read CTest inventory JSON: ${err}" PARENT_SCOPE)
    set(${out_names} "" PARENT_SCOPE)
    return()
  endif()
  set(names)
  if(count GREATER 0)
    # Read the tests array once; each member query then parses the smaller
    # array rather than the full inventory with commands and properties.
    string(JSON tests_json GET "${json}" tests)
    math(EXPR last "${count} - 1")
    foreach(index RANGE 0 ${last})
      string(JSON name GET "${tests_json}" ${index} name)
      list(APPEND names "${name}")
    endforeach()
  endif()
  set(${out_names} "${names}" PARENT_SCOPE)
  set(${out_error} "" PARENT_SCOPE)
endfunction()

# Rows and the header cap from a committed inventory file.
function(inventory_rows path out_rows out_cap out_error)
  if(NOT EXISTS "${path}")
    set(${out_error} "inventory file is missing: ${path}" PARENT_SCOPE)
    set(${out_rows} "" PARENT_SCOPE)
    set(${out_cap} "" PARENT_SCOPE)
    return()
  endif()
  file(STRINGS "${path}" lines)
  set(rows)
  set(cap "")
  foreach(line IN LISTS lines)
    if(line MATCHES "^# Cap: ([0-9]+)$")
      set(cap "${CMAKE_MATCH_1}")
    elseif(line MATCHES "^#")
      # header comment
    elseif(line MATCHES "^[ \t]*$")
      # blank
    else()
      list(APPEND rows "${line}")
    endif()
  endforeach()
  set(${out_rows} "${rows}" PARENT_SCOPE)
  set(${out_cap} "${cap}" PARENT_SCOPE)
  set(${out_error} "" PARENT_SCOPE)
endfunction()

# First problem with the live set against the committed rows, or "".
function(inventory_check json rows header_cap cap out_error out_notice)
  set(error "")
  set(notice "")

  if(NOT rows)
    set(error "inventory is empty; a generated inventory has at least one row")
  endif()

  if(NOT error)
    set(seen)
    foreach(row IN LISTS rows)
      if(row IN_LIST seen)
        set(error "duplicate inventory row: ${row}")
        break()
      endif()
      list(APPEND seen "${row}")
    endforeach()
  endif()

  if(NOT error)
    set(sorted ${rows})
    list(SORT sorted)
    if(NOT rows STREQUAL sorted)
      set(error "inventory is not sorted; regenerate with MODE=update")
    endif()
  endif()

  set(live "")
  if(NOT error)
    live_names("${json}" live names_error)
    if(names_error)
      set(error "${names_error}")
    endif()
  endif()

  if(NOT error)
    # A committed row that is no longer registered is a removal.
    set(missing ${rows})
    foreach(name IN LISTS live)
      list(REMOVE_ITEM missing "${name}")
    endforeach()
    if(missing)
      set(error "registered test(s) missing from inventory (a removal): ${missing}")
    endif()
  endif()

  if(NOT error)
    # A newly registered test is a notice; add it with MODE=update when convenient.
    set(added ${live})
    foreach(row IN LISTS rows)
      list(REMOVE_ITEM added "${row}")
    endforeach()
    if(added)
      set(notice "added test(s) not in inventory: ${added}")
    endif()
  endif()

  if(NOT error)
    list(LENGTH live live_count)
    if(live_count GREATER cap)
      set(error "live test count ${live_count} exceeds cap ${cap}")
    endif()
  endif()

  if(NOT error AND NOT header_cap STREQUAL "${cap}")
    set(error "inventory header cap '${header_cap}' does not match -DCAP=${cap}")
  endif()

  set(${out_error} "${error}" PARENT_SCOPE)
  set(${out_notice} "${notice}" PARENT_SCOPE)
endfunction()

# Write the sorted inventory with its header, generation command, cap and the
# shrink trigger. A milestone close lowers CAP to the live count plus 5 and
# regenerates, so the ratchet tightens after each refresh instead of growing.
function(inventory_write path cap names)
  set(sorted ${names})
  list(SORT sorted)
  list(LENGTH sorted count)
  set(text "# Registered CTest inventory, generated from ctest --show-only=json-v1.\n")
  string(APPEND text "# Do not edit by hand. Regenerate with:\n")
  string(APPEND text "#   cmake --preset ci && cmake -DCTEST=\$(command -v ctest) -DBUILD=build/ci -DINVENTORY=tests/cmake/test-inventory.txt -DCAP=${cap} -DMODE=update -P tests/cmake/test_inventory.cmake\n")
  string(APPEND text "# Cap: ${cap}\n")
  string(APPEND text "# Live count at generation: ${count}\n")
  string(APPEND text "# Shrink trigger: at milestone close, lower CAP to the live count plus 5 and regenerate this file.\n")
  foreach(name IN LISTS sorted)
    string(APPEND text "${name}\n")
  endforeach()
  file(WRITE "${path}" "${text}")
endfunction()

if(SELFTEST)
  if(NOT DEFINED WORK)
    message(FATAL_ERROR "test_inventory self-test: -DWORK is required")
  endif()
  file(MAKE_DIRECTORY "${WORK}")

  function(synthetic_json rows out_json)
    set(tests "")
    foreach(row IN LISTS rows)
      string(APPEND tests "{\"name\":\"${row}\"},")
    endforeach()
    string(REGEX REPLACE ",$" "" tests "${tests}")
    set(${out_json} "{\"tests\":[${tests}]}" PARENT_SCOPE)
  endfunction()

  function(write_case_inventory path cap rows)
    set(text "# Cap: ${cap}\n")
    foreach(row IN LISTS rows)
      string(APPEND text "${row}\n")
    endforeach()
    file(WRITE "${path}" "${text}")
  endfunction()

  # want_error is a prefix of the expected failure, or "" for a pass.
  function(expect_case name json_rows inv_rows cap header_cap want_error want_notice)
    synthetic_json("${json_rows}" json)
    write_case_inventory("${WORK}/${name}.txt" "${header_cap}" "${inv_rows}")
    inventory_rows("${WORK}/${name}.txt" rows file_cap read_error)
    if(read_error)
      message(FATAL_ERROR "test_inventory self-test ${name}: ${read_error}")
    endif()
    if(NOT file_cap STREQUAL "${header_cap}")
      message(FATAL_ERROR "test_inventory self-test ${name}: header cap read '${file_cap}', wrote '${header_cap}'")
    endif()
    inventory_check("${json}" "${rows}" "${file_cap}" "${cap}" error notice)
    if(want_error)
      if(NOT error)
        message(FATAL_ERROR "test_inventory self-test ${name}: expected a failure, got none")
      endif()
      string(FIND "${error}" "${want_error}" position)
      if(NOT position EQUAL 0)
        message(FATAL_ERROR "test_inventory self-test ${name}: expected error '${want_error}', got '${error}'")
      endif()
    elseif(error)
      message(FATAL_ERROR "test_inventory self-test ${name}: unexpected failure: ${error}")
    endif()
    if(want_notice)
      if(NOT notice)
        message(FATAL_ERROR "test_inventory self-test ${name}: expected a notice, got none")
      endif()
      string(FIND "${notice}" "${want_notice}" position)
      if(NOT position EQUAL 0)
        message(FATAL_ERROR "test_inventory self-test ${name}: expected notice '${want_notice}', got '${notice}'")
      endif()
    elseif(notice)
      message(FATAL_ERROR "test_inventory self-test ${name}: unexpected notice: ${notice}")
    endif()
  endfunction()

  expect_case(exact "alpha;beta" "alpha;beta" 5 5 "" "")
  expect_case(removal "alpha" "alpha;beta" 5 5
    "registered test(s) missing from inventory (a removal): beta" "")
  expect_case(addition "alpha;beta" "alpha" 5 5 ""
    "added test(s) not in inventory: beta")
  expect_case(over_cap "alpha;beta;gamma" "alpha;beta;gamma" 2 2
    "live test count 3 exceeds cap 2" "")
  expect_case(duplicate "alpha;beta" "alpha;alpha;beta" 5 5
    "duplicate inventory row: alpha" "")
  expect_case(unsorted "alpha;beta" "beta;alpha" 5 5
    "inventory is not sorted" "")
  expect_case(empty "alpha" "" 5 5
    "inventory is empty" "")
  expect_case(header_cap "alpha" "alpha" 5 4
    "inventory header cap '4' does not match -DCAP=5" "")

  message(STATUS "test_inventory self-test: ok")
else()

foreach(required CTEST BUILD INVENTORY)
  if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
    message(FATAL_ERROR "test_inventory: -D${required} is required")
  endif()
endforeach()
if(NOT DEFINED MODE OR MODE STREQUAL "")
  set(MODE check)
endif()

execute_process(COMMAND "${CTEST}" --test-dir "${BUILD}" --show-only=json-v1
  RESULT_VARIABLE status OUTPUT_VARIABLE json ERROR_VARIABLE stderr)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "test_inventory: ctest --show-only=json-v1 exited ${status}: ${stderr}")
endif()

inventory_rows("${INVENTORY}" rows header_cap rows_error)
# The inventory header is the single source of the cap. An explicit -DCAP is
# still accepted and validated against it, so an override cannot drift.
if(NOT DEFINED CAP OR "${CAP}" STREQUAL "")
  set(CAP "${header_cap}")
endif()
if(rows_error AND NOT (MODE STREQUAL "update" AND NOT EXISTS "${INVENTORY}"))
  message(FATAL_ERROR "test_inventory: ${rows_error}")
endif()

if(MODE STREQUAL "check")
  inventory_check("${json}" "${rows}" "${header_cap}" "${CAP}" error notice)
  if(notice)
    message(STATUS "test_inventory: notice: ${notice}")
  endif()
  if(error)
    message(FATAL_ERROR "test_inventory: ${error}")
  endif()
  list(LENGTH rows row_count)
  message(STATUS "test_inventory: ${row_count} registered tests match the inventory")
elseif(MODE STREQUAL "update")
  live_names("${json}" live names_error)
  if(names_error)
    message(FATAL_ERROR "test_inventory: ${names_error}")
  endif()
  list(LENGTH live live_count)
  if(live_count GREATER CAP)
    message(FATAL_ERROR "test_inventory: live test count ${live_count} exceeds cap ${CAP}; raise the cap deliberately and record why")
  endif()
  inventory_write("${INVENTORY}" "${CAP}" "${live}")
  message(STATUS "test_inventory: wrote ${live_count} tests to ${INVENTORY}")
else()
  message(FATAL_ERROR "test_inventory: MODE must be check or update, got '${MODE}'")
endif()
endif()
