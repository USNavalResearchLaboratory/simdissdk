if(NOT TARGET osgQt::osgQOpenGL)
    return()
endif()

if(WIN32)
    vsi_install_target(osgQt::osgQOpenGL ThirdPartyLibs)
else()
    vsi_install_imported_runtime(
        TARGET osgQt::osgQOpenGL
        UNIX_SONAMES libosgQOpenGL.so
        OPTIONAL
    )
endif()
