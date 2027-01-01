# Turns ui/faces/*.toml into C: sedum_generate_faces(--tables|--names FILE)
function(sedum_generate_faces what output)
    set(root ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..)
    set(generator ${root}/tools/gen_faces.py)
    file(GLOB files CONFIGURE_DEPENDS ${root}/ui/faces/*.toml ${root}/ui/faces/parts/*.toml)
    add_custom_command(OUTPUT ${output}
        COMMAND ${Python3_EXECUTABLE} ${generator} ${root}/ui/faces ${what} ${output}
        DEPENDS ${generator} ${files} ${root}/ui/src/face.c VERBATIM)
endfunction()
