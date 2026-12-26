add_library(panlid2
  Container.cc
  Drawable.cc
  DrawSizePreservingFillContainer.cc
  FontStore.cc
  FramedClock.cc
  GameHost.cc
  InputManager.cc
  PassthroughPipeline.cc
  PipelineStore.cc
  Renderer.cc
  Sprite.cc
  SpriteText.cc
  StbImpl.cc
  StopwatchClock.cc
  TextureStore.cc
  ThrottledFrameClock.cc
  UpdateThread.cc
)

target_compile_definitions(panlid2 PUBLIC GLM_ENABLE_EXPERIMENTAL)

set_target_defaults(panlid2)

target_include_directories(panlid2
  PUBLIC ${PROJECT_SOURCE_DIR}/include
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${Stb_INCLUDE_DIR}
)

target_link_libraries(panlid2
  PUBLIC
  glm::glm
  spdlog::spdlog
  PRIVATE
  SDL3::SDL3
  SDL3_image::SDL3_image
)

include("${PROJECT_SOURCE_DIR}/cmake/slang_shaders.cmake")
panlid_embed_shaders(panlid2
  ${PROJECT_SOURCE_DIR}/assets/shaders/Passthrough.slang
)
# todo also embed fonts for games to use?
# also need mechanism for games to add/embed custom ttf. same for shaders
