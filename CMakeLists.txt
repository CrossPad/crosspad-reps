# REPS -- ESP-IDF component.
#
# The one app of the reps firmware kit (crosspad-app.json "kits"): built into
# that image only. In any other kit it is a component with no sources -- every
# kB of an image is a kB of PSRAM. The requirements stay the same either way:
# ESP-IDF reads them in an early pass that does not know the kit.
#
# The drum synth runs once per audio block on the render thread: RepsDrums.cpp
# is built -O2 over the image's -Os, as the mixer and the USB audio path are.
# The game and the lessons (RepsGame, RepsProgress, RepsLessons) have no
# platform code; tests/ builds them on the host.

set(_reps_srcs "")
set(_reps_kit "full")
if(DEFINED CROSSPAD_FW_KIT)
    set(_reps_kit "${CROSSPAD_FW_KIT}")
endif()
file(READ "${CMAKE_CURRENT_LIST_DIR}/crosspad-app.json" _reps_app_json)
string(JSON _reps_kit_count LENGTH "${_reps_app_json}" kits)
math(EXPR _reps_last "${_reps_kit_count} - 1")
foreach(_i RANGE ${_reps_last})
    string(JSON _k GET "${_reps_app_json}" kits ${_i})
    if(_k STREQUAL _reps_kit)
        file(GLOB _reps_srcs "${CMAKE_CURRENT_LIST_DIR}/src/*.cpp")
    endif()
endforeach()

idf_component_register(
    SRCS ${_reps_srcs}
    REQUIRES
        crosspad-core
        crosspad-gui
        lvgl
)

if(_reps_srcs)
    set_source_files_properties("${CMAKE_CURRENT_LIST_DIR}/src/RepsDrums.cpp" PROPERTIES COMPILE_OPTIONS -O2)
    # WHOLE_ARCHIVE keeps the REGISTER_APP-generated _register_Reps_app()
    # alive through linking -- main calls it via AppRegistry_InitAll().
    set_property(TARGET ${COMPONENT_LIB} PROPERTY WHOLE_ARCHIVE ON)
endif()
