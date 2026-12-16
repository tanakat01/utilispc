cmake_minimum_required(VERSION 3.18)
project(UtiLispC VERSION 1.15 LANGUAGES C)

include(GNUInstallDirs)
include(CTest)

set(source_dir "${CMAKE_CURRENT_SOURCE_DIR}/utilispc/src")
set(kit "${CMAKE_CURRENT_BINARY_DIR}/share/utilisp")
file(MAKE_DIRECTORY "${kit}/include")
foreach(header constdef.h defvar.h cmpdef.h)
  configure_file("${source_dir}/${header}" "${kit}/include/${header}" COPYONLY)
endforeach()
configure_file(cmake/config.h.in "${kit}/include/config.h")
configure_file(cmake/version.c.in generated/version.c @ONLY)

file(GLOB_RECURSE library_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/utilispc/lib/*.l")
foreach(lisp ${library_sources})
  file(RELATIVE_PATH relative "${CMAKE_CURRENT_SOURCE_DIR}/utilispc/lib" "${lisp}")
  configure_file("${lisp}" "${kit}/${relative}" COPYONLY)
  list(APPEND embedded_library "${kit}/${relative}")
endforeach()
if(APPLE)
  set(SHARED_OPTION "-dynamiclib -undefined dynamic_lookup")
else()
  set(SHARED_OPTION "-shared -fPIC")
endif()
configure_file(utilispc/lib/lispcomp/dump.l.in "${kit}/lispcomp/dump.l" @ONLY)

set(runtime_sources
  main.c alloc.c eval.c init.c input.c output.c sysfnfix.c sysfnlist.c
  err.c sysfnspec.c sysfnmis.c sysfncd.c sysfnpred.c sysfnio.c sysfnvec.c
  sysfnmap.c sysfnhash.c sysfneval.c sysfnstg.c sysfnsym.c sysfnerr.c
  sysfnsys.c sysfnnum.c gc.c makecode.c sysfnflo.c bignum.c)
list(TRANSFORM runtime_sources PREPEND "${source_dir}/")
add_executable(utilisp ${runtime_sources} "${CMAKE_CURRENT_BINARY_DIR}/generated/version.c")
set_target_properties(utilisp PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED TRUE)
target_include_directories(utilisp PRIVATE "${kit}/include" "${source_dir}")
target_compile_options(utilisp PRIVATE -fno-strict-aliasing -Wno-pointer-sign
  "$<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-deprecated-non-prototype>")
target_link_libraries(utilisp PRIVATE m)

if(EMSCRIPTEN)
  target_sources(utilisp PRIVATE "${source_dir}/web.c")
  target_compile_definitions(utilisp PRIVATE
    UTILISP_LIB_PATH="/usr/share/utilisp/" UTILISP_HEADER_PATH="/usr/share/utilisp/include/"
    UTILISP="/utilisp" LISPSYS="lispsys.l" NO_DYNAMIC_LOAD)
  target_compile_options(utilisp PRIVATE -sSUPPORT_LONGJMP=emscripten)
  target_link_options(utilisp PRIVATE
    -sSUPPORT_LONGJMP=emscripten
    -sMODULARIZE=1
    -sALLOW_MEMORY_GROWTH=1
    -sSTACK_SIZE=2097152
    -sFORCE_FILESYSTEM=1
    "-sEXPORTED_FUNCTIONS=['_utilisp_web_init','_utilisp_web_eval']"
    "-sEXPORTED_RUNTIME_METHODS=['ccall','FS']"
    --embed-file "${kit}@/usr/share/utilisp")
  set_property(TARGET utilisp APPEND PROPERTY LINK_DEPENDS
    ${embedded_library} "${kit}/lispcomp/dump.l")
  set_target_properties(utilisp PROPERTIES SUFFIX ".mjs"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/site")
  file(GLOB katex_fonts CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/web"
    "${CMAKE_CURRENT_SOURCE_DIR}/web/vendor/katex/fonts/*.woff2")
  foreach(asset index.html notebook.css notebook.js notebook-document.mjs notebook-math.mjs kernel.js
      vendor/markdown-it.esm.min.mjs vendor/markdown-it.LICENSE.txt
      vendor/mdit-tex.mjs vendor/mdit-helper.mjs vendor/mdit-math.LICENSE.txt
      vendor/katex/katex.mjs vendor/katex/katex.min.css
      vendor/katex/LICENSE.txt vendor/katex/fonts/OFL.txt ${katex_fonts})
    configure_file("web/${asset}" "${CMAKE_CURRENT_BINARY_DIR}/site/${asset}" COPYONLY)
  endforeach()
  foreach(notice LICENSE THIRD_PARTY_NOTICES.md)
    configure_file("${notice}" "${CMAKE_CURRENT_BINARY_DIR}/site/${notice}" COPYONLY)
  endforeach()
else()
  target_sources(utilisp PRIVATE "${source_dir}/proglink.c")
  target_compile_definitions(utilisp PRIVATE
    UTILISP_LIB_PATH="${kit}/" UTILISP_HEADER_PATH="${kit}/include/"
    UTILISP_INSTALL_LIB_PATH="${CMAKE_INSTALL_FULL_DATADIR}/utilisp/"
    UTILISP="$<TARGET_FILE:utilisp>" LISPSYS="lispsys.l")
  target_link_libraries(utilisp PRIVATE ${CMAKE_DL_LIBS})
  set_target_properties(utilisp PROPERTIES ENABLE_EXPORTS TRUE)
  install(TARGETS utilisp DESTINATION "${CMAKE_INSTALL_BINDIR}")
  install(DIRECTORY "${kit}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/utilisp")
  install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION "${CMAKE_INSTALL_DOCDIR}")
endif()

if(BUILD_TESTING)
  if(EMSCRIPTEN)
    find_program(NODE_EXECUTABLE node)
    if(NODE_EXECUTABLE)
      add_test(NAME wasm
        COMMAND "${NODE_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/wasm.mjs"
          "$<TARGET_FILE:utilisp>")
      set_tests_properties(wasm PROPERTIES TIMEOUT 30)
      add_test(NAME notebook
        COMMAND "${NODE_EXECUTABLE}" --test "${CMAKE_CURRENT_SOURCE_DIR}/tests/notebook.mjs")
    endif()
  else()
    add_test(NAME native
      COMMAND "${CMAKE_COMMAND}" "-Dutilisp=$<TARGET_FILE:utilisp>"
        "-Dscript=${CMAKE_CURRENT_SOURCE_DIR}/tests/native.l"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/native.cmake")
    set_tests_properties(native PROPERTIES TIMEOUT 35)
  endif()
endif()
