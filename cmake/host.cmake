# Common settings of the PC builds (tests and simulator).
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
add_compile_options(-O1)
include(${CMAKE_CURRENT_LIST_DIR}/deps.cmake)

# For project code only; libraries keep their own warnings to themselves.
function(sedum_strict target)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -Werror)
endfunction()
