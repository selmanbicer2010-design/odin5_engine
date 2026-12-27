
include(CMakeFindDependencyMacro)
find_dependency(simdjson)

####### Expanded from @PACKAGE_INIT@ by configure_package_config_file() #######
####### Any changes to this file will be overwritten by the next CMake run ####
####### The input file was fastgltfConfig.cmake.in                            ########

get_filename_component(PACKAGE_PREFIX_DIR "${CMAKE_CURRENT_LIST_DIR}/../../" ABSOLUTE)

macro(set_and_check _var _file)
  set(${_var} "${_file}")
  if(NOT EXISTS "${_file}")
    message(FATAL_ERROR "File or directory ${_file} referenced by variable ${_var} does not exist !")
  endif()
endmacro()

macro(check_required_components _NAME)
  foreach(comp ${${_NAME}_FIND_COMPONENTS})
    if(NOT ${_NAME}_${comp}_FOUND)
      if(${_NAME}_FIND_REQUIRED_${comp})
        set(${_NAME}_FOUND FALSE)
      endif()
    endif()
  endforeach()
endmacro()

####################################################################################

include(CMakeFindDependencyMacro)

# When fastgltf downloads simdjson/simdutf it is part of this package, but we need to find it again if not.
if (ON)
    find_dependency(simdjson 5.4.0)
endif ()
if (ON)
    find_dependency(simdutf 9.5.1)
endif ()

include("${CMAKE_CURRENT_LIST_DIR}/fastgltf-targets.cmake")

check_required_components(fastgltf)
