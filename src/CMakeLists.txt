add_library(panlid2
  Box.cc
  Drawable.cc
  Game.cc
)

target_compile_definitions(panlid2 PUBLIC GLM_ENABLE_EXPERIMENTAL)

set_target_defaults(panlid2)

target_include_directories(panlid2
  PUBLIC ${CMAKE_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(panlid2
  PUBLIC
    SDL3::SDL3
    glm::glm
    magic_enum::magic_enum
)

target_compile_features(panlid2 PUBLIC cxx_std_23)

