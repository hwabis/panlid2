find_program(SLANGC_EXE slangc REQUIRED)

function(panlid_embed_shaders target)
  file(GLOB SHADER_DEPS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/shaders/*.slang")
  set(GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated_shaders")
  set(GENERATED_HEADERS "")

  foreach(SRC ${ARGN})
    get_filename_component(NAME "${SRC}" NAME_WE)
    set(SPV "${GEN_DIR}/${NAME}.spv")
    set(HDR "${GEN_DIR}/${NAME}.spv.h")

    add_custom_command(
      OUTPUT "${HDR}"
      COMMAND ${CMAKE_COMMAND} -E make_directory "${GEN_DIR}"
      COMMAND "${SLANGC_EXE}" "${SRC}" -target spirv -o "${SPV}" -I "${PROJECT_SOURCE_DIR}/assets/shaders" -profile spirv_1_3
      COMMAND ${CMAKE_COMMAND} -DINPUT=${SPV} -DOUTPUT=${HDR} -DVAR_NAME=${NAME}_spv
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/bin_to_header.cmake"
      DEPENDS "${SRC}" ${SHADER_DEPS} VERBATIM
    )
    list(APPEND GENERATED_HEADERS "${HDR}")
  endforeach()

  target_sources(${target} PRIVATE ${GENERATED_HEADERS})
  target_include_directories(${target} PRIVATE "${GEN_DIR}")
endfunction()
