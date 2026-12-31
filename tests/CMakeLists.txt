add_test_executable(panlid2-tests panlid2
  audio/AudioStoreTests.cc
  audio/TrackTests.cc
  graphics/drawables/ClickableContainerTests.cc
  graphics/drawables/DrawSizePreservingFillContainerTests.cc
  graphics/drawables/SpriteTextTests.cc
  graphics/transforms/EasingTests.cc
  graphics/transforms/TransformableTests.cc
  graphics/transforms/TransformableThreadSafetyTests.cc
  graphics/ContainerTests.cc
  graphics/DrawableClockTests.cc
  graphics/DrawableHitTestTests.cc
  graphics/DrawableTransformTests.cc
  graphics/DrawableSchedulerTests.cc
  graphics/DrawTreeTests.cc
  graphics/SizingTests.cc
  input/ClickTests.cc
  input/HostControlTests.cc
  input/HoverTests.cc
  input/MouseAndKeyTests.cc
  input/ResizeTests.cc
  input/SdlInputMapTests.cc
  pipelines/PipelineStoreTests.cc
  resources/DependencyContainerTests.cc
  textures/TextureStoreTests.cc
  textures/text/FontStoreTests.cc
  threading/SchedulerTests.cc
  threading/ThreadSafetyTests.cc
  threading/TripleBufferTests.cc
  timing/FramedClockTests.cc
  timing/ManualClockTests.cc
  timing/StopwatchClockTests.cc
  GameHostTests.cc
  UpdateThreadListener.cc
)

include("${PROJECT_SOURCE_DIR}/cmake/copy_assets.cmake")
panlid_copy_assets(panlid2-tests "${CMAKE_CURRENT_SOURCE_DIR}/assets")
