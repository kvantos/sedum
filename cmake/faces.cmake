# Turns ui/faces/*.toml into C: sedum_generate_faces(--tables|--names FILE)
function(sedum_generate_faces what output)
    set(root ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..)
    set(generator ${root}/tools/gen_faces.py)
    file(GLOB files CONFIGURE_DEPENDS ${root}/ui/faces/*.toml ${root}/ui/faces/parts/*.toml)
    add_custom_command(OUTPUT ${output}
        COMMAND ${Python3_EXECUTABLE} ${generator} ${root}/ui/faces ${what} ${output}
        DEPENDS ${generator} ${files} ${root}/ui/src/face.c VERBATIM)
endfunction()

# For programs on the PC that load changed layout files while they run
function(sedum_live_faces target)
    set(root ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..)
    target_sources(${target} PRIVATE ${root}/sim/live.c)
    target_include_directories(${target} PRIVATE ${root}/ui/src)
    target_compile_definitions(${target} PRIVATE LIVE_PYTHON="${Python3_EXECUTABLE}" LIVE_COMPILER="${CMAKE_C_COMPILER}"
        LIVE_GENERATOR="${root}/tools/gen_faces.py" LIVE_INCLUDE="${root}/ui/src" FACES_DIR="${root}/ui/faces")
    target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
endfunction()
