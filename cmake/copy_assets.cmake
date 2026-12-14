function(panlid_copy_assets target source_dir)
  add_custom_target(${target}_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${source_dir}"
    "$<TARGET_FILE_DIR:${target}>/assets"
    COMMENT "Copying assets for ${target}"
    VERBATIM)
  add_dependencies(${target} ${target}_assets)
endfunction()
