find_package(GEOS CONFIG QUIET)
if(NOT TARGET GEOS::geos OR NOT TARGET GEOS::geos_c)
    return()
endif()

if(WIN32)
    vsi_install_target(GEOS::geos ThirdPartyLibs)
    vsi_install_target(GEOS::geos_c ThirdPartyLibs)
else()
    vsi_install_imported_runtime(
        TARGET GEOS::geos
        UNIX_SONAMES libgeos.so libgeos_c.so
    )
endif()
