set(PANLID_ASSETS_DIR "${CMAKE_CURRENT_LIST_DIR}/../assets" CACHE INTERNAL "")

function(panlid_copy_assets target source_dir)
  add_custom_target(${target}_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PANLID_ASSETS_DIR}"
    "$<TARGET_FILE_DIR:${target}>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${source_dir}"
    "$<TARGET_FILE_DIR:${target}>/assets"
    COMMENT "Copying assets for ${target}"
    VERBATIM)
  add_dependencies(${target} ${target}_assets)
endfunction()
