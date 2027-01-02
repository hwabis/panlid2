find_program(SLANGC_EXE slangc REQUIRED)

set(PANLID2_SHADER_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/../include/panlid2/shaders" CACHE INTERNAL "")
set(PANLID2_BIN_TO_HEADER_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/bin_to_header.cmake" CACHE INTERNAL "")

function(panlid_embed_shaders target)
  file(GLOB PANLID2_SHADER_DEPS CONFIGURE_DEPENDS "${PANLID2_SHADER_INCLUDE_DIR}/*.slang")
  set(GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated_shaders")
  set(GENERATED_HEADERS "")

  foreach(SRC ${ARGN})
    get_filename_component(NAME "${SRC}" NAME_WE)
    set(SPV "${GEN_DIR}/${NAME}.spv")
    set(HDR "${GEN_DIR}/${NAME}.spv.h")

    add_custom_command(
      OUTPUT "${HDR}"
      COMMAND ${CMAKE_COMMAND} -E make_directory "${GEN_DIR}"
      COMMAND "${SLANGC_EXE}" "${SRC}" -target spirv -fvk-use-entrypoint-name -o "${SPV}" -I "${PANLID2_SHADER_INCLUDE_DIR}" -profile spirv_1_3 COMMAND ${CMAKE_COMMAND} -DINPUT=${SPV} -DOUTPUT=${HDR} -DVAR_NAME=${NAME}_spv
      -P "${PANLID2_BIN_TO_HEADER_SCRIPT}"
      DEPENDS "${SRC}" ${PANLID2_SHADER_DEPS} VERBATIM
    )
    list(APPEND GENERATED_HEADERS "${HDR}")
  endforeach()

  target_sources(${target} PRIVATE ${GENERATED_HEADERS})
  target_include_directories(${target} PRIVATE "${GEN_DIR}")
endfunction()
