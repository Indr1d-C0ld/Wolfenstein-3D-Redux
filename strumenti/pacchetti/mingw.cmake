# Costruire Officina per Windows x86-64 da Linux, con llvm-mingw (clang, libc++, UCRT) e SDL3 per MinGW.
#   LLVM_MINGW   cartella di llvm-mingw          https://github.com/mstorsjo/llvm-mingw/releases
#   SDL3_MINGW   cartella x86_64-w64-mingw32 di SDL3-devel-…-mingw      https://github.com/libsdl-org/SDL/releases
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
foreach(v LLVM_MINGW SDL3_MINGW)
  if(NOT DEFINED ENV{${v}})
    message(FATAL_ERROR "manca la variabile ${v}: vedi strumenti/pacchetti/mingw.cmake")
  endif()
endforeach()
set(tripla x86_64-w64-mingw32)
set(CMAKE_CXX_COMPILER "$ENV{LLVM_MINGW}/bin/${tripla}-clang++")
set(CMAKE_RC_COMPILER "$ENV{LLVM_MINGW}/bin/${tripla}-windres")
set(CMAKE_FIND_ROOT_PATH "$ENV{LLVM_MINGW}/${tripla}" "$ENV{SDL3_MINGW}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(SDL3_DIR "$ENV{SDL3_MINGW}/lib/cmake/SDL3" CACHE PATH "SDL3 per MinGW")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")                  # il runtime del C++ dentro l'eseguibile: accanto resta solo SDL3.dll
