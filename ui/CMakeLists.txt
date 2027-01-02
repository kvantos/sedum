# A plain library for the PC builds, and a component for ESP-IDF. Includes LVGL, limited by lv_conf.h.
if(NOT CMAKE_SCRIPT_MODE_FILE) # ESP-IDF first reads this file as a script, where the option is an error
    set(watch CONFIGURE_DEPENDS)
endif()
file(GLOB sources ${watch} ${CMAKE_CURRENT_LIST_DIR}/src/*.c ${CMAKE_CURRENT_LIST_DIR}/fonts/*.c)
set(faces ${CMAKE_CURRENT_BINARY_DIR}/faces.c)
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/deps.cmake)
sedum_get_lvgl()
file(GLOB_RECURSE lvgl_sources ${LVGL_DIR}/src/*.c)
list(FILTER lvgl_sources EXCLUDE REGEX "/src/(drivers|libs)/") # not used

if(ESP_PLATFORM)
    idf_component_register(SRCS ${sources} ${faces} ${lvgl_sources} INCLUDE_DIRS include
        PRIV_INCLUDE_DIRS src fonts . ${LVGL_DIR}/include ${LVGL_DIR} REQUIRES core)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE LV_CONF_INCLUDE_SIMPLE)
    set_source_files_properties(${lvgl_sources} PROPERTIES COMPILE_OPTIONS -w)
else()
    add_library(lvgl STATIC ${lvgl_sources})
    target_include_directories(lvgl SYSTEM PUBLIC ${LVGL_DIR}/include ${LVGL_DIR})
    target_include_directories(lvgl PUBLIC ${CMAKE_CURRENT_LIST_DIR})
    target_compile_definitions(lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE)
    target_compile_options(lvgl PRIVATE -w -fno-sanitize=all)
    add_library(sedum_ui STATIC ${sources} ${faces})
    target_include_directories(sedum_ui PUBLIC include PRIVATE src fonts)
    target_link_libraries(sedum_ui PUBLIC sedum_core PRIVATE lvgl)
    sedum_strict(sedum_ui)
    target_link_libraries(lvgl INTERFACE $<LINK_ONLY:sedum_ui>) # its default font is one of ours
endif()

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    include(${CMAKE_CURRENT_LIST_DIR}/../cmake/faces.cmake)
    sedum_generate_faces(--tables ${faces})
endif()
