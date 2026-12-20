cmake_minimum_required(VERSION 3.16)
project(pendu LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(PENDU_WERROR "Treat compiler warnings as errors" OFF)

# The game rules, the text folding and the word list: no terminal I/O.
add_library(pendu_core STATIC src/game.cpp src/text.cpp src/words.cpp)
target_include_directories(pendu_core PUBLIC src)

add_executable(pendu src/main.cpp)
target_link_libraries(pendu PRIVATE pendu_core)
target_compile_definitions(pendu PRIVATE
  PENDU_DEFAULT_WORDS="${CMAKE_CURRENT_SOURCE_DIR}/data/liste_francais.txt")

foreach(target pendu_core pendu)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
    if(PENDU_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endforeach()

include(CTest)
if(BUILD_TESTING)
  add_executable(pendu_tests tests/test_pendu.cpp)
  target_link_libraries(pendu_tests PRIVATE pendu_core)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(pendu_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(PENDU_WERROR)
      target_compile_options(pendu_tests PRIVATE -Werror)
    endif()
  endif()
  add_test(NAME unit COMMAND pendu_tests)

  # Play whole games through stdin, the way a person would, and compare the
  # whole transcript with the expected one.
  foreach(game win lose)
    add_test(NAME play_${game}
      COMMAND ${CMAKE_COMMAND}
        -DPENDU=$<TARGET_FILE:pendu>
        "-DARGS=--words;${CMAKE_CURRENT_SOURCE_DIR}/tests/data/words.txt"
        -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/tests/data/${game}.txt
        -DEXPECT=${CMAKE_CURRENT_SOURCE_DIR}/tests/data/${game}.expected
        -DEXPECT_CODE=0
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/play.cmake)
  endforeach()

  # The real word list loads and has 7-letter words; empty stdin = abandoned game (exit 1).
  add_test(NAME real_word_list
    COMMAND ${CMAKE_COMMAND}
      -DPENDU=$<TARGET_FILE:pendu>
      "-DARGS=--length;7"
      -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/tests/data/empty.txt
      -DEXPECT_CODE=1
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/play.cmake)
  set_tests_properties(real_word_list PROPERTIES
    PASS_REGULAR_EXPRESSION "trouve le mot de 7 lettres")
endif()
