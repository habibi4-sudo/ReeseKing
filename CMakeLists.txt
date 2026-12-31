cmake_minimum_required(VERSION 3.22)

# =====================================================================================================
#  THE REESE KING - Reese synthesizer by OCR Audio.  plugins.json is the single source of truth.
#  The The Reese King Builder (ReeseKing-Builder.bat / .command) sets these options for you.
# =====================================================================================================
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/plugins.json" FX_JSON)
string(JSON FX_VERSION GET "${FX_JSON}" version)
string(JSON FX_COMPANY GET "${FX_JSON}" company)
string(JSON FX_COMPANY_CODE GET "${FX_JSON}" companyCode)
string(JSON FX_BUNDLE_PREFIX GET "${FX_JSON}" bundleIdPrefix)
string(JSON FX_SUITE GET "${FX_JSON}" suiteName)
string(JSON FX_WEBSITE GET "${FX_JSON}" website)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

project(ReeseKing VERSION ${FX_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # no VC++ redistributable needed
set(FX_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

# ---------------------------------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------------------------------
option(FX_DEVELOPER_BUILD "DEV build: unlocked forever, no trial, no license. Never give one to customers. Off = RELEASE" OFF)
set(FX_PLUGINS "" CACHE STRING "Semicolon list of plug-in folders to build (empty = all)")
set(FX_JUCE_TAG "9.0.6" CACHE STRING "JUCE git tag to download")
set(FX_JUCE_DIR "" CACHE PATH "Local JUCE checkout (empty = ./JUCE if present, else download)")
option(FX_BUILD_AU "Also build Audio Units on macOS (Logic / GarageBand)" OFF)
option(FX_BUILD_STANDALONE "Also build each effect as a standalone app (.exe / .app) that runs without a DAW" ON)
option(FX_COPY_AFTER_BUILD "Copy each plug-in into the system plug-in folder after building" OFF)
option(FX_SNAPSHOTS "Build the headless test: presets, save/recall, licensing, screenshots (development)" OFF)
set(FX_CPU_THREADS "0" CACHE STRING "Max compiler processes per plug-in on Windows/MSVC (0 = all cores). The Builder sets this.")
option(FX_LTO "Link-time optimisation (slower, heavier builds; tiny speed gain) - off by default" OFF)
option(FX_INSTALLER_FILES_ONLY "Only write the installer scripts (no JUCE, no compiling) - used by CI packaging" OFF)

# ---------------------------------------------------------------------------------------------------
# Plug-in list (honouring FX_PLUGINS)
# ---------------------------------------------------------------------------------------------------
string(JSON FX_COUNT LENGTH "${FX_JSON}" plugins)
math(EXPR FX_LAST "${FX_COUNT} - 1")
set(FX_SELECTED "")
foreach(i RANGE ${FX_LAST})
    string(JSON folder GET "${FX_JSON}" plugins ${i} folder)
    if(NOT FX_PLUGINS OR folder IN_LIST FX_PLUGINS)
        list(APPEND FX_SELECTED ${i})
    endif()
endforeach()

# ---------------------------------------------------------------------------------------------------
# Installer scripts: <build>/installer/windows/*.iss (Inno Setup) and <build>/installer/plugins.txt (macOS)
# ---------------------------------------------------------------------------------------------------
set(FX_INST "${CMAKE_BINARY_DIR}/installer")
file(MAKE_DIRECTORY "${FX_INST}/windows")
file(TO_NATIVE_PATH "${FX_ROOT}" FX_ROOT_NATIVE)
set(FX_NS_UUID "6f7c1f3e-0a1d-4c5e-9f00-0c0a0d10fa11")   # never change: keeps Windows upgrade ids stable
set(FX_LIST_TXT "")
set(FX_ISS_LIST "")
set(FX_BUNDLE_COMPONENTS "")
set(FX_BUNDLE_FILES "")
set(FX_BUNDLE_ICONS "")
set(FX_CATS_SEEN "")
foreach(i RANGE ${FX_LAST})    # every plug-in gets its scripts; the lists below honour the selection
    string(JSON folder GET "${FX_JSON}" plugins ${i} folder)
    string(JSON pname  GET "${FX_JSON}" plugins ${i} name)
    string(JSON pver   GET "${FX_JSON}" plugins ${i} version)
    string(JSON pcat   GET "${FX_JSON}" plugins ${i} category)
    string(JSON pdesc  GET "${FX_JSON}" plugins ${i} description)
    string(APPEND FX_LIST_TXT "${folder}|${pname}|${pver}|${pdesc}|${pcat}\n")
    string(REPLACE " " "-" fileBase "${pname}")
    string(UUID guid NAMESPACE ${FX_NS_UUID} NAME "${FX_BUNDLE_PREFIX}.${folder}" TYPE SHA1 UPPER)
    string(REPLACE " " "" catId "${pcat}")
    string(TOLOWER "${catId}" catId)
    string(TOLOWER "${folder}" compId)
    set(src "Source: \"{#SourceDir}\\${pname}.vst3\\*\"; DestDir: \"{commoncf64}\\VST3\\OCR Audio\\${pname}.vst3\"; Flags: ignoreversion recursesubdirs createallsubdirs")
    set(exists "DirExists(SourceDir + \"\\${pname}.vst3\")")
    # the standalone app (if it was built): Program Files\OCR Audio\<name>.exe + a Start-menu shortcut
    set(appExists "FileExists(SourceDir + \"\\Standalone\\${pname}.exe\")")
    set(appSrc "Source: \"{#SourceDir}\\Standalone\\${pname}.exe\"; DestDir: \"{commonpf64}\\OCR Audio\"; Flags: ignoreversion")
    set(appIcon "Name: \"{group}\\${pname}\"; Filename: \"{commonpf64}\\OCR Audio\\${pname}.exe\"")
    file(WRITE "${FX_INST}/windows/${folder}.iss"
        "; generated by CMake from plugins.json - edit installer/windows/Common.isi instead\n"
        "#define AppId \"{{${guid}}\"\n#define AppName \"${pname}\"\n#define AppVersion \"${pver}\"\n"
        "#define OutputBase \"${fileBase}-${pver}-Windows-Setup\"\n#define KeyPageAfter \"wpLicense\"\n"
        "#define RepoDir \"${FX_ROOT_NATIVE}\"\n#include \"${FX_ROOT_NATIVE}\\installer\\windows\\Common.isi\"\n\n[Files]\n${src}\n"
        "#if ${appExists}\n${appSrc}\n\n[Icons]\n${appIcon}\n#endif\n")
    if(i IN_LIST FX_SELECTED)
        list(APPEND FX_ISS_LIST "${FX_INST}/windows/${folder}.iss")
    endif()
    if(NOT catId IN_LIST FX_CATS_SEEN)
        list(APPEND FX_CATS_SEEN ${catId})
        set(FX_CATNAME_${catId} "${pcat}")
        set(FX_CATCOND_${catId} "${exists}")
    else()
        set(FX_CATCOND_${catId} "${FX_CATCOND_${catId}} || ${exists}")
    endif()
    # Inno wants each plug-in right under its category; plug-ins that aren't built yet are left out automatically
    string(APPEND FX_CAT_ITEMS_${catId} "#if ${exists}\nName: \"${catId}\\${compId}\"; Description: \"${pname}  -  ${pdesc}\"; Types: full custom\n#endif\n")
    string(APPEND FX_BUNDLE_FILES "#if ${exists}\n${src}; Components: ${catId}\\${compId}\n#endif\n")
    string(APPEND FX_BUNDLE_FILES "#if ${exists} && ${appExists}\n${appSrc}; Components: ${catId}\\${compId}\n#endif\n")
    string(APPEND FX_BUNDLE_ICONS "#if ${exists} && ${appExists}\n${appIcon}; Components: ${catId}\\${compId}\n#endif\n")
endforeach()
foreach(catId IN LISTS FX_CATS_SEEN)
    string(APPEND FX_BUNDLE_COMPONENTS "#if ${FX_CATCOND_${catId}}\nName: \"${catId}\"; Description: \"${FX_CATNAME_${catId}}\"; Types: full custom\n#endif\n${FX_CAT_ITEMS_${catId}}")
endforeach()
string(UUID bundleGuid NAMESPACE ${FX_NS_UUID} NAME "${FX_BUNDLE_PREFIX}.bundle" TYPE SHA1 UPPER)
file(WRITE "${FX_INST}/windows/Bundle.iss"
    "; generated by CMake from plugins.json - the MASTER BUNDLE: the customer ticks the plug-ins they want.\n"
    "; It contains every plug-in found in SourceDir (build them first), with the license-key page.\n"
    "#define AppId \"{{${bundleGuid}}\"\n#define AppName \"The Reese King\"\n#define AppVersion \"${FX_VERSION}\"\n"
    "#define OutputBase \"ReeseKing-Bundle-${FX_VERSION}-Windows-Setup\"\n#define KeyPageAfter \"wpSelectComponents\"\n#define IsBundle\n"
    "#define RepoDir \"${FX_ROOT_NATIVE}\"\n#include \"${FX_ROOT_NATIVE}\\installer\\windows\\Common.isi\"\n\n"
    "[Types]\nName: \"full\"; Description: \"Every plug-in\"\nName: \"custom\"; Description: \"Choose plug-ins\"; Flags: iscustom\n\n"
    "[Components]\n${FX_BUNDLE_COMPONENTS}\n[Files]\n${FX_BUNDLE_FILES}\n[Icons]\n${FX_BUNDLE_ICONS}")
list(LENGTH FX_SELECTED FX_N_SELECTED)
string(REPLACE ";" "\n" FX_ISS_LINES "${FX_ISS_LIST}")
file(WRITE "${FX_INST}/windows/installers.txt" "${FX_ISS_LINES}\n")      # single installers (selected plug-ins)
file(WRITE "${FX_INST}/windows/bundle.txt" "${FX_INST}/windows/Bundle.iss\n")
file(WRITE "${FX_INST}/plugins.txt" "${FX_LIST_TXT}")                    # every plug-in (macOS)
set(FX_SEL_FOLDERS "")
foreach(i IN LISTS FX_SELECTED)
    string(JSON folder GET "${FX_JSON}" plugins ${i} folder)
    list(APPEND FX_SEL_FOLDERS ${folder})
endforeach()
string(REPLACE ";" "\n" FX_SEL_LINES "${FX_SEL_FOLDERS}")
file(WRITE "${FX_INST}/selected.txt" "${FX_SEL_LINES}\n")                # build order for one-at-a-time builds
message(STATUS "The Reese King: installer scripts in ${FX_INST} (${FX_N_SELECTED} plug-in(s) selected)")

if(FX_INSTALLER_FILES_ONLY)
    return()
endif()

# A RELEASE build without the public key would have nothing to check licenses with, so it isn't made at all.
file(READ "${FX_ROOT}/Source/ocr_licensing/LicenseServerConfig.h" FX_KEY_H)
if(NOT FX_DEVELOPER_BUILD AND NOT (FX_KEY_H MATCHES "publicKeyModulusHex *= *\"[0-9a-fA-F][0-9a-fA-F]+\"" AND FX_KEY_H MATCHES "activateUrl *= *\"https://"))
    message(FATAL_ERROR "RELEASE build, but licensing isn't set up in Source/ocr_licensing/LicenseServerConfig.h.\n"
                        "Builder > LICENSE SETUP > APPLY writes it. For an unlocked build of your own: -DFX_DEVELOPER_BUILD=ON")
endif()

# ---------------------------------------------------------------------------------------------------
# JUCE
# ---------------------------------------------------------------------------------------------------
if(FX_JUCE_DIR)
    add_subdirectory(${FX_JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG ${FX_JUCE_TAG} GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# The panel (rendered from the 3D model in art/) + fonts
set(KING_ART "")
foreach(s oxblood porcelain verdigris warehouse carbon walnut marble magma glacier amethyst vapor midas camo chrome bubblegum scrapyard serpent nebula blueprint)
    list(APPEND KING_ART assets/skins/${s}_panel.jpg assets/skins/${s}_crown.jpg assets/skins/${s}_vcap.png assets/skins/${s}_hcap.png assets/skins/${s}_thumb.jpg)
endforeach()
juce_add_binary_data(KingAssets SOURCES ${KING_ART} assets/fonts/BarlowSemiCondensed-Bold.ttf assets/fonts/SairaStencilOne.ttf assets/ocr_crown_mask.png assets/library/presets.gz)
set_target_properties(KingAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)
set(FX_SYNTH_SOURCES
    ${FX_ROOT}/plugins/ReeseKing/PluginProcessor.cpp
    ${FX_ROOT}/plugins/ReeseKing/PluginEditor.cpp
    ${FX_ROOT}/plugins/ReeseKing/Overlays.cpp
    ${FX_ROOT}/plugins/ReeseKing/Pages.cpp
    ${FX_ROOT}/plugins/ReeseKing/Banks.cpp
    ${FX_ROOT}/plugins/ReeseKing/BankPage.cpp
    ${FX_ROOT}/plugins/ReeseKing/Presets.cpp
    ${FX_ROOT}/Source/ocr_licensing/OCRLicensing.cpp)
set(FX_COMMON_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    OCR_FORCE_DEVELOPER_BUILD=$<BOOL:${FX_DEVELOPER_BUILD}>)

# ---------------------------------------------------------------------------------------------------
# The activator (license key in the installers) - same licensing code as the plug-ins
# ---------------------------------------------------------------------------------------------------
juce_add_console_app(OCRActivate PRODUCT_NAME "OCRActivate" COMPANY_NAME "${FX_COMPANY}" BUNDLE_ID "${FX_BUNDLE_PREFIX}.activator")
target_sources(OCRActivate PRIVATE activator/OCRActivate.cpp Source/ocr_licensing/OCRLicensing.cpp)
target_include_directories(OCRActivate PRIVATE Source)
target_compile_definitions(OCRActivate PRIVATE ${FX_COMMON_DEFS})
target_link_libraries(OCRActivate PRIVATE juce::juce_core juce::juce_events juce::juce_cryptography
                      PUBLIC juce::juce_recommended_config_flags fx_cpu_limit)
if(MINGW)
    target_link_options(OCRActivate PRIVATE -static)
endif()

# ---------------------------------------------------------------------------------------------------
# Plug-ins
# ---------------------------------------------------------------------------------------------------
# CPU limit: an interface target linked AFTER JUCE's flags, so its /MPn overrides JUCE's /MP (= every core)
add_library(fx_cpu_limit INTERFACE)
if(MSVC)
    target_compile_options(fx_cpu_limit INTERFACE /bigobj)     # big translation units (engine + editor): more sections than MSVC's default allows
endif()
if(MSVC AND FX_CPU_THREADS GREATER 0)
    target_compile_options(fx_cpu_limit INTERFACE /MP${FX_CPU_THREADS})
    message(STATUS "The Reese King: compiling with at most ${FX_CPU_THREADS} processes per plug-in")
endif()

set(FX_FORMATS VST3)
if(APPLE AND FX_BUILD_AU)
    list(APPEND FX_FORMATS AU)
endif()
if(FX_BUILD_STANDALONE)
    list(APPEND FX_FORMATS Standalone)
endif()
set(FX_BUILT "")
foreach(i IN LISTS FX_SELECTED)
    string(JSON folder GET "${FX_JSON}" plugins ${i} folder)
    string(JSON pname  GET "${FX_JSON}" plugins ${i} name)
    string(JSON pcode  GET "${FX_JSON}" plugins ${i} code)
    string(JSON pver   GET "${FX_JSON}" plugins ${i} version)
    string(JSON pcat   GET "${FX_JSON}" plugins ${i} category)
    string(JSON pnum   GET "${FX_JSON}" plugins ${i} number)
    string(JSON pdesc  GET "${FX_JSON}" plugins ${i} description)
    string(JSON pkind ERROR_VARIABLE noKind GET "${FX_JSON}" plugins ${i} kind)
    if(noKind)
        set(pkind "effect")
    endif()
    string(JSON pfiles ERROR_VARIABLE noFiles GET "${FX_JSON}" plugins ${i} audioFiles)
    if(noFiles OR NOT pfiles)
        set(pfiles OFF)
    else()
        set(pfiles ON)
    endif()

    juce_add_plugin(${folder}
        PRODUCT_NAME "${pname}"
        VERSION ${pver}
        COMPANY_NAME "${FX_COMPANY}"
        BUNDLE_ID "${FX_BUNDLE_PREFIX}.${folder}"
        ICON_BIG "${FX_ROOT}/assets/icon.png"
        PLUGIN_MANUFACTURER_CODE ${FX_COMPANY_CODE}
        PLUGIN_CODE ${pcode}
        DESCRIPTION "${pdesc}"
        FORMATS ${FX_FORMATS}
        VST3_CATEGORIES Instrument Synth Stereo
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        VST3_AUTO_MANIFEST FALSE
        COPY_PLUGIN_AFTER_BUILD ${FX_COPY_AFTER_BUILD})

    target_sources(${folder} PRIVATE ${FX_SYNTH_SOURCES})
    target_include_directories(${folder} PRIVATE ${FX_ROOT}/plugins/${folder} ${FX_ROOT}/Source)
    target_compile_definitions(${folder} PUBLIC ${FX_COMMON_DEFS} FX_PRODUCT_NAME="${pname}" FX_PRODUCT_ID="${folder}" FX_VERSION="${pver}")
    if(MSVC)
        target_compile_options(${folder} PRIVATE /fp:fast /O2 /bigobj /wd4456 /wd4458 /wd4244 /wd4310)
    else()
        target_compile_options(${folder} PRIVATE -ffast-math -O3)
    endif()
    target_link_libraries(${folder}
        PRIVATE KingAssets juce::juce_audio_utils juce::juce_dsp juce::juce_cryptography
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags fx_cpu_limit)
    if(MINGW)
        target_link_options(${folder} PUBLIC -static)
    endif()
    if(FX_LTO)
        target_link_libraries(${folder} PUBLIC juce::juce_recommended_lto_flags)
    endif()
    list(APPEND FX_BUILT ${folder})

    if(FX_SNAPSHOTS)      # headless test: every preset, save/recall, licensing, screenshots
        juce_add_console_app(${folder}_Test PRODUCT_NAME "${folder}Test")
        target_sources(${folder}_Test PRIVATE ${FX_ROOT}/tests/king_test.cpp ${FX_ROOT}/tests/Hooks.cpp)
        target_compile_definitions(${folder}_Test PRIVATE KING_TEST_FILES="${FX_ROOT}/tests")
        target_include_directories(${folder}_Test PRIVATE $<TARGET_PROPERTY:${folder},INCLUDE_DIRECTORIES>)
        target_compile_definitions(${folder}_Test PRIVATE $<TARGET_PROPERTY:${folder},COMPILE_DEFINITIONS>)
        target_link_libraries(${folder}_Test PRIVATE ${folder} KingAssets)
    endif()
endforeach()

list(LENGTH FX_BUILT FX_BUILT_N)
if(FX_DEVELOPER_BUILD)
    message(STATUS "The Reese King ${FX_VERSION}: DEV build (unlocked, no licensing) - ${FX_BUILT_N} plug-in(s)")
else()
    message(STATUS "The Reese King ${FX_VERSION}: RELEASE build (30-day trial + OCR Audio license) - ${FX_BUILT_N} plug-in(s)")
endif()
