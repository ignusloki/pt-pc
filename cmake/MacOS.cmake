# macOS (docs/macos.md): Vulkan there is MoltenVK, Vulkan 1.4 on Metal (Apache-2.0). The official release's libMoltenVK.dylib,
# pinned by its SHA-256 like the other downloads, goes next to pt, where the game looks for it in a build folder; the app
# bundle (tools/macos/make_app.py) carries it in Contents/Frameworks. PT_MOLTENVK_LIBRARY takes a local one instead.
# One build per CPU architecture, arm64 on Apple silicon and x86_64 on Intel: ggml's CPU variants (the voice recognizer) are
# chosen from the target's processor, so a universal build would only get one architecture's variants. The default is the host's.
target_link_libraries(pt_engine PUBLIC "-framework CoreFoundation")
configure_file("${CMAKE_SOURCE_DIR}/docs/enhanced-rendering/hdr-post-licenses.txt" "${CMAKE_BINARY_DIR}/licenses/HDR-post-processing-MIT.txt" COPYONLY)
configure_file("${google_sbc_SOURCE_DIR}/LICENSE" "${CMAKE_BINARY_DIR}/licenses/google-libsbc-LICENSE.txt" COPYONLY)

if(CMAKE_OSX_ARCHITECTURES MATCHES ";")
  message(FATAL_ERROR "Build macOS for one architecture at a time (CMAKE_OSX_ARCHITECTURES=arm64 or x86_64), not \"${CMAKE_OSX_ARCHITECTURES}\"; docs/macos.md")
endif()
set(PT_MOLTENVK_VERSION "1.4.2")
set(PT_MOLTENVK_SHA256 f95765a6229cb7b915990a2890ce12ebe36a730b021545d3d52ae69ce4c4024e)
set(PT_MOLTENVK_LIBRARY "" CACHE FILEPATH "libMoltenVK.dylib to ship instead of the pinned MoltenVK release")
set(PT_MOLTENVK_DIR "${CMAKE_BINARY_DIR}/_deps/moltenvk-${PT_MOLTENVK_VERSION}")
set(pt_moltenvk_tar "${PT_MOLTENVK_DIR}/MoltenVK-macos.tar")
set(pt_moltenvk_dylib "${PT_MOLTENVK_DIR}/MoltenVK/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib")
set(pt_moltenvk_license "${PT_MOLTENVK_DIR}/MoltenVK/LICENSE")
if(NOT EXISTS "${pt_moltenvk_dylib}" OR NOT EXISTS "${pt_moltenvk_license}")
  if(EXISTS "${pt_moltenvk_tar}")
    file(SHA256 "${pt_moltenvk_tar}" pt_moltenvk_existing)
  else()
    set(pt_moltenvk_existing "")
  endif()
  if(NOT pt_moltenvk_existing STREQUAL PT_MOLTENVK_SHA256)
    file(DOWNLOAD "https://github.com/KhronosGroup/MoltenVK/releases/download/v${PT_MOLTENVK_VERSION}/MoltenVK-macos.tar" "${pt_moltenvk_tar}"
      EXPECTED_HASH SHA256=${PT_MOLTENVK_SHA256} STATUS pt_moltenvk_status)
    list(GET pt_moltenvk_status 0 pt_moltenvk_code)
    if(NOT pt_moltenvk_code EQUAL 0)
      file(REMOVE "${pt_moltenvk_tar}")
      message(FATAL_ERROR "cannot download MoltenVK ${PT_MOLTENVK_VERSION}: ${pt_moltenvk_status}")
    endif()
  endif()
  file(ARCHIVE_EXTRACT INPUT "${pt_moltenvk_tar}" DESTINATION "${PT_MOLTENVK_DIR}"
    PATTERNS "MoltenVK/LICENSE" "MoltenVK/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib")
endif()
if(PT_MOLTENVK_LIBRARY)
  set(pt_moltenvk_dylib "${PT_MOLTENVK_LIBRARY}")
endif()
foreach(game pt pt_release)
add_custom_command(TARGET ${game} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${pt_moltenvk_dylib}" "$<TARGET_FILE_DIR:${game}>/libMoltenVK.dylib"
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${game}>/licenses"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${pt_moltenvk_license}" "$<TARGET_FILE_DIR:${game}>/licenses/MoltenVK_LICENSE.txt" VERBATIM)

endforeach()

add_executable(pt_setup_macos EXCLUDE_FROM_ALL installer/Native/setup_macos.mm src/engine/platform/os.cpp)
target_include_directories(pt_setup_macos PRIVATE src installer/Native "${CMAKE_BINARY_DIR}/generated")
add_dependencies(pt_setup_macos pt_version)
target_compile_options(pt_setup_macos PRIVATE "$<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>")
target_link_libraries(pt_setup_macos PRIVATE zlibstatic Threads::Threads "-framework Cocoa")

target_sources(pt_engine PRIVATE src/engine/platform/macos_permissions.mm)
set_source_files_properties(src/engine/platform/macos_permissions.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
target_link_libraries(pt_engine PUBLIC "-framework AVFoundation" "-framework Foundation")

target_sources(pt_engine PRIVATE src/engine/render/macos_hdr.mm)
set_source_files_properties(src/engine/render/macos_hdr.mm src/engine/render/macos_window_trace.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
target_link_libraries(pt_engine PUBLIC "-framework AppKit" "-framework QuartzCore")
option(PT_MACOS_RUNTIME_LOGS "Write engine logs and allow optional frame diagnostics on macOS" ON)
if(PT_MACOS_RUNTIME_LOGS)
  target_sources(pt_engine PRIVATE src/engine/render/macos_window_trace.mm)
  target_link_libraries(pt_engine PUBLIC "-framework ScreenCaptureKit" "-framework CoreMedia" "-framework CoreVideo")
else()
  target_compile_definitions(pt_engine PUBLIC PT_NO_RUNTIME_LOGS=1)
endif()

set_source_files_properties(tests/macos_renderer_support.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
add_executable(pt_macos_hdr_test tests/macos_hdr_test.mm tests/macos_metalfx_start_test.mm tests/macos_renderer_support.mm)
target_compile_options(pt_macos_hdr_test PRIVATE "-fobjc-arc")
target_link_libraries(pt_macos_hdr_test PRIVATE pt_engine "-framework Metal")
add_custom_command(TARGET pt_macos_hdr_test POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${pt_moltenvk_dylib}" "$<TARGET_FILE_DIR:pt_macos_hdr_test>/libMoltenVK.dylib" VERBATIM)

# MetalFX scaling is optional at runtime. Its framework and Objective-C++ source remain Apple-only.
if(NOT pt_moltenvk_dylib MATCHES "[.]dylib$" OR NOT EXISTS "${pt_moltenvk_dylib}")
  message(FATAL_ERROR "PT_MOLTENVK_LIBRARY must name an existing libMoltenVK.dylib")
endif()
option(PT_METALFX "Build the Apple MetalFX upscaler and available frame interpolator" ON)
if(PT_METALFX)
  find_library(PT_METAL_FRAMEWORK Metal REQUIRED)
  find_library(PT_METALFX_FRAMEWORK MetalFX REQUIRED)
  target_sources(pt_engine PRIVATE src/engine/render/upscale/metalfx_backend.mm src/engine/render/upscale/metalfx_hdr.mm)
  target_compile_definitions(pt_engine PUBLIC PT_WITH_METALFX=1)
  target_link_libraries(pt_engine PUBLIC ${PT_METAL_FRAMEWORK} ${PT_METALFX_FRAMEWORK})
endif()
add_executable(pt_metalfx_hdr_test tests/metalfx_hdr_test.mm)
target_link_libraries(pt_metalfx_hdr_test PRIVATE pt_engine)
foreach(game pt pt_release)
  set_target_properties(${game} PROPERTIES BUILD_RPATH "@executable_path;@executable_path/../Frameworks")
endforeach()
