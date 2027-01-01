# A plain library for the PC builds, and a component for ESP-IDF.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(sources alarm alert calendar city_names fields i18n records sedum timers timezone tz_data view)
list(TRANSFORM sources PREPEND "src/")
list(TRANSFORM sources APPEND ".c")
set(translations ${CMAKE_CURRENT_BINARY_DIR}/translations.c)
set(face_names ${CMAKE_CURRENT_BINARY_DIR}/face_names.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${sources} ${translations} ${face_names} INCLUDE_DIRS include)
    set(core ${COMPONENT_LIB})
else()
    add_library(sedum_core STATIC ${sources} ${translations} ${face_names})
    target_include_directories(sedum_core PUBLIC include)
    sedum_strict(sedum_core)
    set(core sedum_core)
endif()

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set(po_dir ${CMAKE_CURRENT_LIST_DIR}/../po)
    set(generator ${CMAKE_CURRENT_LIST_DIR}/../tools/gen_i18n.py)
    add_custom_command(OUTPUT ${translations}
        COMMAND ${Python3_EXECUTABLE} ${generator} ${po_dir} ${translations}
        DEPENDS ${generator} ${po_dir}/ru.po ${po_dir}/fr.po ${po_dir}/es.po ${po_dir}/de.po VERBATIM)
    include(${CMAKE_CURRENT_LIST_DIR}/../cmake/faces.cmake)
    sedum_generate_faces(--names ${face_names})
endif()
