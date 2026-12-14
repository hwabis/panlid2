include(CTest)
include(Catch)

function(set_target_defaults target)
  set_target_properties(${target} PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
  )

  target_compile_features(${target} PUBLIC cxx_std_23)

  target_compile_options(${target} PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:GNU>:-Wno-missing-field-initializers>
    $<$<CXX_COMPILER_ID:Clang>:-Wno-missing-designated-field-initializers>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
  )
endfunction()

function(add_test_executable target test_lib)
  if(NOT ARGN)
    message(FATAL_ERROR
      "add_test_executable called without any source files for target: ${target}"
    )
  endif()

  add_executable(${target} ${ARGN})
  set_target_defaults(${target})

  target_include_directories(${target} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/src
  )

  target_link_libraries(${target} PRIVATE
    ${test_lib}
    Catch2::Catch2WithMain
  )

  catch_discover_tests(${target}
    ADD_TAGS_AS_LABELS
  )
endfunction()
