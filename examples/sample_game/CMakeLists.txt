add_executable(sample_game
  Main.cc
)

target_link_libraries(sample_game PRIVATE panlid2)

panlid_embed_shaders(sample_game
  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/Pulse.slang
)

include("${PROJECT_SOURCE_DIR}/cmake/copy_assets.cmake")
panlid_copy_assets(sample_game "${CMAKE_CURRENT_SOURCE_DIR}/assets")
