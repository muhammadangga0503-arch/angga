cmake_minimum_required(VERSION 3.22)

project(OneMixHeritageEngine VERSION 3.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# UI mode:  OFF (default) = lightweight native JUCE UI  (good for 2 GB RAM)
#           ON            = HTML UI via WebView2        (like ONE_MIX_PRO.exe)
# The audio / ASIO / DSP backend is identical either way.
#   cmake -B build -DOMH_WEBVIEW=ON   # for the WebView build
# ---------------------------------------------------------------------------
option(OMH_WEBVIEW "Build the WebView2 (HTML) UI instead of the lightweight native UI" OFF)

include(FetchContent)

if(DEFINED JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    message(STATUS "Using local JUCE at ${JUCE_SOURCE_DIR}")
    add_subdirectory(${JUCE_SOURCE_DIR} JUCE)
else()
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(ASIO_SDK_DIR "" CACHE PATH "Path to the Steinberg ASIO SDK (contains common/iasiodrv.h)")

# --- Create the app target (WebView needs extra JUCE capabilities) ----------
if(OMH_WEBVIEW)
    juce_add_gui_app(OneMixHeritageEngine
        PRODUCT_NAME "ONE MIX HERITAGE V3 Engine"
        COMPANY_NAME "OneMix" VERSION 3.0.0
        NEEDS_WEB_BROWSER TRUE
        NEEDS_WEBVIEW2 TRUE)
else()
    juce_add_gui_app(OneMixHeritageEngine
        PRODUCT_NAME "ONE MIX HERITAGE V3 Engine"
        COMPANY_NAME "OneMix" VERSION 3.0.0)
endif()

juce_generate_juce_header(OneMixHeritageEngine)

# --- Common sources ---------------------------------------------------------
target_sources(OneMixHeritageEngine PRIVATE
    Source/Main.cpp
    Source/AudioHost.cpp
    Source/engine/GraphEngine.cpp)

# --- UI-specific sources ----------------------------------------------------
if(OMH_WEBVIEW)
    target_sources(OneMixHeritageEngine PRIVATE Source/ui/WebViewComponent.cpp)

    file(GLOB_RECURSE WEBUI_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/WebUI/*")
    juce_add_binary_data(OneMixWebUI SOURCES ${WEBUI_FILES})
    set_target_properties(OneMixWebUI PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
    target_link_libraries(OneMixHeritageEngine PRIVATE OneMixWebUI)

    target_compile_definitions(OneMixHeritageEngine PRIVATE OMH_WEBVIEW=1)
    message(STATUS "UI mode: WebView2 (HTML). Heavier RAM (~300-450 MB).")
else()
    target_sources(OneMixHeritageEngine PRIVATE Source/ui/NativeComponent.cpp)
    target_compile_definitions(OneMixHeritageEngine PRIVATE OMH_WEBVIEW=0)
    message(STATUS "UI mode: native-lite (default). Low RAM (~40-80 MB).")
endif()

target_include_directories(OneMixHeritageEngine PRIVATE Source)

# --- ASIO (optional) --------------------------------------------------------
if(ASIO_SDK_DIR AND EXISTS "${ASIO_SDK_DIR}/common/iasiodrv.h")
    message(STATUS "ASIO SDK found -> enabling JUCE_ASIO")
    target_compile_definitions(OneMixHeritageEngine PRIVATE JUCE_ASIO=1)
    target_include_directories(OneMixHeritageEngine PRIVATE
        "${ASIO_SDK_DIR}/common" "${ASIO_SDK_DIR}/host" "${ASIO_SDK_DIR}/host/pc")
else()
    message(STATUS "ASIO SDK not set (ASIO_SDK_DIR). Building WITHOUT ASIO.")
endif()

target_compile_definitions(OneMixHeritageEngine PRIVATE
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:OneMixHeritageEngine,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:OneMixHeritageEngine,JUCE_VERSION>")

target_link_libraries(OneMixHeritageEngine PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
