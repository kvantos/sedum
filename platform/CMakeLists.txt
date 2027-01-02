# A plain library for the PC builds, and a component for ESP-IDF.
if(ESP_PLATFORM)
    idf_component_register(SRCS src/runner.c src/tone.c INCLUDE_DIRS include REQUIRES core ui)
else()
    add_library(sedum_platform STATIC src/runner.c src/tone.c)
    target_include_directories(sedum_platform PUBLIC include)
    target_link_libraries(sedum_platform PUBLIC sedum_core sedum_ui)
    sedum_strict(sedum_platform)
endif()
