add_library(panlid2
  AudioStore.cc
  ClickableContainer.cc
  Container.cc
  Drawable.cc
  DrawSizePreservingFillContainer.cc
  Easing.cc
  FontStore.cc
  FramedClock.cc
  GameHost.cc
  InputManager.cc
  MiniaudioImpl.cc
  PassthroughPipeline.cc
  PipelineStore.cc
  Renderer.cc
  RoundedBoxPipeline.cc
  Sample.cc
  Scheduler.cc
  Sprite.cc
  SpriteText.cc
  StbImpl.cc
  StopwatchClock.cc
  TextureStore.cc
  ThreadSafety.cc
  ThrottledFrameClock.cc
  Track.cc
  Transformable.cc
  TransformSequence.cc
  UpdateThread.cc
)

target_compile_definitions(panlid2 PUBLIC GLM_ENABLE_EXPERIMENTAL)

set_target_defaults(panlid2)

target_include_directories(panlid2
  PUBLIC ${PROJECT_SOURCE_DIR}/include
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${Stb_INCLUDE_DIR}
  ${MINIAUDIO_INCLUDE_DIRS}
)

if(UNIX AND NOT APPLE)
  target_link_libraries(panlid2 PRIVATE pthread m dl)
endif()

target_link_libraries(panlid2
  PUBLIC
  glm::glm
  magic_enum::magic_enum
  spdlog::spdlog
  PRIVATE
  SDL3::SDL3
  SDL3_image::SDL3_image
)

include("${PROJECT_SOURCE_DIR}/cmake/slang_shaders.cmake")
panlid_embed_shaders(panlid2
  ${PROJECT_SOURCE_DIR}/src/shaders/Passthrough.slang
  ${PROJECT_SOURCE_DIR}/src/shaders/RoundedBox.slang
)
