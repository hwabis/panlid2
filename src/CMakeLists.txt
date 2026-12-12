add_library(panlid2
  Box.cc
  Container.cc
  Drawable.cc
  FramedClock.cc
  GameHost.cc
  PassthroughPipeline.cc
  PipelineStore.cc
  Renderer.cc
  StopwatchClock.cc
)

target_compile_definitions(panlid2 PUBLIC GLM_ENABLE_EXPERIMENTAL)

set_target_defaults(panlid2)

target_include_directories(panlid2
  PUBLIC ${PROJECT_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(panlid2
  PUBLIC
  SDL3::SDL3
  glm::glm
  magic_enum::magic_enum
)

include("${PROJECT_SOURCE_DIR}/cmake/slang_shaders.cmake")
panlid_embed_shaders(panlid2
  ${PROJECT_SOURCE_DIR}/assets/shaders/Passthrough.slang
)
