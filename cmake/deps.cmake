# Downloads the pinned libraries into third_party/ (ignored by Git) and checks them. Used by every build.
# Git submodules are not possible here: this repository uses SHA-256 object names, the libraries use SHA-1.
set(SEDUM_THIRD_PARTY "${CMAKE_CURRENT_LIST_DIR}/../third_party")

function(sedum_dependency name version url hash) # the rest: parts of the archive to unpack
    set(dir "${SEDUM_THIRD_PARTY}/${name}-${version}")
    if(EXISTS "${dir}/.complete")
        return()
    endif()
    set(archive "${SEDUM_THIRD_PARTY}/${name}-${version}.tar.gz")
    message(STATUS "Getting ${name} ${version}")
    file(DOWNLOAD "${url}" "${archive}" EXPECTED_HASH SHA256=${hash} SHOW_PROGRESS)
    list(TRANSFORM ARGN PREPEND "${name}-${version}/")
    file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${SEDUM_THIRD_PARTY}" PATTERNS ${ARGN})
    file(TOUCH "${dir}/.complete")
    file(REMOVE "${archive}")
endfunction()

function(sedum_get_lvgl)
    sedum_dependency(lvgl 9.6.1 https://github.com/lvgl/lvgl/archive/refs/tags/v9.6.1.tar.gz
        5ceff62b9d773b9c7b6e4f5ff062433c38283a5cc902ebff31dcc8ff19d9d7b8
        "src/*" "include/*" "*.h" "LICENCE.txt")
    set(LVGL_DIR "${SEDUM_THIRD_PARTY}/lvgl-9.6.1" PARENT_SCOPE)
endfunction()

function(sedum_get_unity)
    sedum_dependency(Unity 2.7.0 https://github.com/ThrowTheSwitch/Unity/archive/refs/tags/v2.7.0.tar.gz
        e84eb301ca7967831e68b1728f911e87fa2d345d8ddb64f897bc2f2ee24a321c "src/*" "LICENSE.txt")
    set(UNITY_DIR "${SEDUM_THIRD_PARTY}/Unity-2.7.0" PARENT_SCOPE)
endfunction()
