# Rejects a cast of a bitwise-NOT constant to a narrower integer type, e.g.
# `(uint8_t)~0x08u`. MSVC reports C4310 "cast truncates constant value" for
# this, and the hosted build treats warnings as errors, so it fails the Windows
# legs. Clang and GCC accept it silently, and pull-request CI is Linux only, so
# nothing else catches it before a release.
#
#   cmake -DROOT=<source tree> -P no_truncating_constant_cast.cmake
#
# The source roots below are scanned relative to ROOT, which lets the self-test
# fixtures use the same code path as the real tree.

cmake_minimum_required(VERSION 3.25)

set(roots src runner libretro host tests)

set(pattern "\\((uint8_t|uint16_t|uint32_t|int8_t|int16_t)\\)~[0-9]")

set(bad "")
foreach(root IN LISTS roots)
  file(GLOB_RECURSE sources RELATIVE "${ROOT}"
    "${ROOT}/${root}/*.c" "${ROOT}/${root}/*.h")
  foreach(source IN LISTS sources)
    # The self-test fixtures deliberately contain the rejected shape.
    if(source MATCHES "hygiene/fixtures/")
      continue()
    endif()
    # Vendored header, not ours to change.
    if(source MATCHES "libretro/libretro\\.h$")
      continue()
    endif()
    file(STRINGS "${ROOT}/${source}" lines)
    set(number 0)
    foreach(line IN LISTS lines)
      math(EXPR number "${number} + 1")
      if(line MATCHES "${pattern}")
        list(APPEND bad "${source}:${number}: ${line}")
      endif()
    endforeach()
  endforeach()
endforeach()

if(bad)
  string(REPLACE ";" "\n  " listing "${bad}")
  message(FATAL_ERROR
    "Cast of a bitwise-NOT constant to a narrower type (MSVC C4310):\n  ${listing}\n"
    "Write the mask as a value that fits the target type instead, for example "
    "`x = (uint8_t)(x & 0xF7u)` rather than `x &= (uint8_t)~0x08u`.")
endif()
