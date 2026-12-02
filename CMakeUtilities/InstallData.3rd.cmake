if(NOT INSTALL_THIRDPARTY_LIBRARIES)
    return()
endif()

# vsi_imported_target_location(TARGET_NAME OUTPUT_VARIABLE)
#
# Return the preferred runtime/import location for an imported target.
#
# Resolution order:
#   1. IMPORTED_LOCATION_RELEASE
#   2. IMPORTED_LOCATION
#
# OUTPUT_VARIABLE is set in the caller scope. It is set to an empty string when
# TARGET_NAME does not exist or has no usable imported location.
#
# This helper intentionally does not inspect Debug, RelWithDebInfo, or other
# configuration-specific locations. InstallData.3rd runtime installation uses
# the Release artifact as the package-layout anchor, matching the legacy
# installation rules it replaces.
function(vsi_imported_target_location TARGET_NAME OUTPUT_VARIABLE)
    if(NOT TARGET "${TARGET_NAME}")
        set(${OUTPUT_VARIABLE} "" PARENT_SCOPE)
        return()
    endif()

    get_target_property(_VSI_LOCATION "${TARGET_NAME}" IMPORTED_LOCATION_RELEASE)

    if(NOT _VSI_LOCATION)
        get_target_property(_VSI_LOCATION "${TARGET_NAME}" IMPORTED_LOCATION)
    endif()

    if(NOT _VSI_LOCATION OR _VSI_LOCATION MATCHES "-NOTFOUND$")
        set(${OUTPUT_VARIABLE} "" PARENT_SCOPE)
        return()
    endif()

    set(${OUTPUT_VARIABLE} "${_VSI_LOCATION}" PARENT_SCOPE)
endfunction()

# vsi_install_imported_runtime(
#   TARGET <imported-target>
#   [COMPONENT <install-component>]
#   [DESTINATION <install-destination>]
#   [FILES]
#   [OPTIONAL]
#   [WINDOWS_FILES <dll>...]
#   [UNIX_SONAMES <libname.so>...]
# )
#
# Install runtime files for a package represented by an imported CMake target.
#
# TARGET
#   Imported target used to locate the package prefix. The Release imported
#   location is preferred, with the generic imported location as fallback.
#
# COMPONENT
#   CMake install component. Defaults to ThirdPartyLibs.
#
# DESTINATION
#   Runtime installation destination. Defaults to PROJECT_INSTALL_SHARED_DIR.
#
# WINDOWS_FILES
#   DLL names installed from <package-prefix>/bin. They are installed for
#   Release, RelWithDebInfo, MinSizeRel, and empty configurations.
#
# WINDOWS_DEBUG_FILES
#   DLL names installed from <package-prefix>/bin for the Debug configuration.
#
# UNIX_SONAMES
#   Unversioned shared-library names located beside the imported target, such
#   as libcurl.so or libhdf5.so. get_symlinks() installs the shared-library
#   symlink chain with its versioned library.
#
# FILES
#   Use install(FILES) instead of install(PROGRAMS). Most runtime libraries use
#   PROGRAMS to preserve existing behavior. FILES is available for libraries
#   whose existing install rule intentionally uses install(FILES).
#
# OPTIONAL
#   Mark generated install rules OPTIONAL. This permits package layouts where a
#   target is present but a requested runtime file is absent.
#
# INSTALL_THIRDPARTY_LIBRARIES
#   When explicitly false, this helper performs no target inspection and adds
#   no install rules.
#
# The helper is intentionally limited to ordinary imported-runtime layouts.
# Packages with plugin trees, data files, Debug/Release filename filtering,
# Python extension layouts, or special executable installation remain in their
# dedicated InstallData.3rd modules.
function(vsi_install_imported_runtime)
    if(DEFINED INSTALL_THIRDPARTY_LIBRARIES AND NOT INSTALL_THIRDPARTY_LIBRARIES)
        return()
    endif()
    cmake_parse_arguments(ARG
        "FILES;OPTIONAL"
        "TARGET;COMPONENT;DESTINATION"
        "WINDOWS_FILES;WINDOWS_DEBUG_FILES;UNIX_SONAMES"
        ${ARGN}
    )

    if(NOT ARG_TARGET)
        message(FATAL_ERROR "vsi_install_imported_runtime requires TARGET")
    endif()
    if(NOT ARG_COMPONENT)
        set(ARG_COMPONENT ThirdPartyLibs)
    endif()
    if(NOT ARG_DESTINATION)
        set(ARG_DESTINATION "${PROJECT_INSTALL_SHARED_DIR}")
    endif()
    set(_VSI_INSTALL_OPTIONAL)
    if(ARG_OPTIONAL)
        set(_VSI_INSTALL_OPTIONAL OPTIONAL)
    endif()

    vsi_imported_target_location("${ARG_TARGET}" _VSI_RUNTIME_LOCATION)
    if(NOT _VSI_RUNTIME_LOCATION)
        return()
    endif()

    # Imported locations normally reside under <prefix>/lib or <prefix>/lib64
    # Windows runtime DLLs are expected under the corresponding <prefix>/bin
    get_filename_component(_VSI_LIBRARY_DIR "${_VSI_RUNTIME_LOCATION}" DIRECTORY)
    get_filename_component(_VSI_ROOT_DIR "${_VSI_LIBRARY_DIR}" DIRECTORY)

    if(WIN32)
        # Install all the Windows DLLs/EXEs for release-related builds (-MD)
        foreach(_VSI_FILE IN LISTS ARG_WINDOWS_FILES)
            set(_VSI_SOURCE "${_VSI_ROOT_DIR}/bin/${_VSI_FILE}")

            if(ARG_FILES)
                install(FILES "${_VSI_SOURCE}"
                    DESTINATION "${ARG_DESTINATION}"
                    COMPONENT "${ARG_COMPONENT}"
                    CONFIGURATIONS Release RelWithDebInfo MinSizeRel ""
                    ${_VSI_INSTALL_OPTIONAL})
            else()
                install(PROGRAMS "${_VSI_SOURCE}"
                    DESTINATION "${ARG_DESTINATION}"
                    COMPONENT "${ARG_COMPONENT}"
                    CONFIGURATIONS Release RelWithDebInfo MinSizeRel ""
                    ${_VSI_INSTALL_OPTIONAL})
            endif()
        endforeach()

        # Same install, but for Debug configurations (-MDd)
        foreach(_VSI_FILE IN LISTS ARG_WINDOWS_DEBUG_FILES)
            set(_VSI_SOURCE "${_VSI_ROOT_DIR}/bin/${_VSI_FILE}")

            if(ARG_FILES)
                install(FILES "${_VSI_SOURCE}"
                    DESTINATION "${ARG_DESTINATION}"
                    COMPONENT "${ARG_COMPONENT}"
                    CONFIGURATIONS Debug
                    ${_VSI_INSTALL_OPTIONAL})
            else()
                install(PROGRAMS "${_VSI_SOURCE}"
                    DESTINATION "${ARG_DESTINATION}"
                    COMPONENT "${ARG_COMPONENT}"
                    CONFIGURATIONS Debug
                    ${_VSI_INSTALL_OPTIONAL})
            endif()
        endforeach()
    elseif(UNIX)
        foreach(_VSI_SONAME IN LISTS ARG_UNIX_SONAMES)
            set(_VSI_SOURCE "${_VSI_LIBRARY_DIR}/${_VSI_SONAME}")

            if(EXISTS "${_VSI_SOURCE}")
                get_symlinks("${_VSI_SOURCE}" _VSI_SYMLINKS)

                if(ARG_FILES)
                    install(FILES ${_VSI_SYMLINKS}
                        DESTINATION "${ARG_DESTINATION}"
                        COMPONENT "${ARG_COMPONENT}"
                        ${_VSI_INSTALL_OPTIONAL})
                else()
                    install(PROGRAMS ${_VSI_SYMLINKS}
                        DESTINATION "${ARG_DESTINATION}"
                        COMPONENT "${ARG_COMPONENT}"
                        ${_VSI_INSTALL_OPTIONAL})
                endif()
            endif()
        endforeach()
    endif()
endfunction()

# Configure the install() statements for third party libraries
include(InstallData.3rd.GDAL)
include(InstallData.3rd.GEOS)
include(InstallData.3rd.MrSID)
include(InstallData.3rd.OSG)
include(InstallData.3rd.osgEarth)
include(InstallData.3rd.osgQOpenGL)
include(InstallData.3rd.osgQt)
include(InstallData.3rd.Qt5)
include(InstallData.3rd.Qt6)

# Ordinary imported runtime libraries; dependencies of OSG, GDAL, osgEarth, etc.
vsi_install_imported_runtime(TARGET CURL::libcurl WINDOWS_FILES libcurl.dll UNIX_SONAMES libcurl.so OPTIONAL)
vsi_install_imported_runtime(TARGET expat::expat WINDOWS_FILES libexpat.dll UNIX_SONAMES libexpat.so OPTIONAL)
vsi_install_imported_runtime(TARGET hdf5::hdf5 WINDOWS_FILES hdf5.dll hdf5_hl.dll UNIX_SONAMES libhdf5.so libhdf5_hl.so OPTIONAL)
vsi_install_imported_runtime(TARGET JPEG::JPEG WINDOWS_FILES jpeg10.dll UNIX_SONAMES libjpeg.so OPTIONAL)
vsi_install_imported_runtime(TARGET OpenSSL::SSL WINDOWS_FILES libcrypto-3-x64.dll libssl-3-x64.dll UNIX_SONAMES libcrypto.so libssl.so OPTIONAL)
vsi_install_imported_runtime(TARGET PNG::PNG WINDOWS_FILES libpng16.dll UNIX_SONAMES libpng16.so OPTIONAL)
vsi_install_imported_runtime(TARGET TIFF::tiff WINDOWS_FILES tiff.dll UNIX_SONAMES libtiff.so OPTIONAL)
vsi_install_imported_runtime(TARGET WebP::webp WINDOWS_FILES libwebp.dll libsharpyuv.dll UNIX_SONAMES libwebp.so libsharpyuv.so OPTIONAL)
vsi_install_imported_runtime(TARGET ZLIB::ZLIB WINDOWS_FILES libz.dll UNIX_SONAMES libz.so OPTIONAL)
