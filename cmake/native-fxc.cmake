# Native Windows equivalent of edplugin_common_fxc. The upstream Linux build remains available.
if(NOT CMAKE_HOST_WIN32)
  message(FATAL_ERROR "EDATM_NATIVE_BUILD requires a Windows host")
endif()
if(NOT EDATM_FXC)
  file(GLOB _fxc_candidates "C:/Program Files (x86)/Windows Kits/10/bin/*/x64/fxc.exe")
  list(SORT _fxc_candidates COMPARE NATURAL)
  if(_fxc_candidates)
    list(POP_BACK _fxc_candidates EDATM_FXC)
  endif()
endif()
if(NOT EXISTS "${EDATM_FXC}")
  message(FATAL_ERROR "Set EDATM_FXC to the Windows SDK x64 fxc.exe")
endif()
function(edplugin_common_fxc out profile entry var source)
  add_custom_command(
    OUTPUT "${out}"
    COMMAND "${EDATM_FXC}" /nologo ${ARGN} /T ${profile} /E ${entry} /Vn ${var} /Fh "${out}" "${source}"
    DEPENDS "${source}"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    COMMENT "fxc ${profile} ${var}"
    VERBATIM)
endfunction()
