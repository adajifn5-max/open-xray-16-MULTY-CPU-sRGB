add_library(xrAPI)

target_sources(xrAPI PRIVATE
    # stdafx.h
    stdafx_a.h
    # stdafx.cpp
    stdafx_a.cpp
    xrAPI.cpp
)

target_include_directories(xrAPI
    PRIVATE
    "${XRAY_SOURCE_DIR}/src"
)

target_compile_definitions(xrAPI
    PRIVATE
    XRAPI_EXPORTS
)

set_target_properties(xrAPI PROPERTIES
    PREFIX ""
)

target_precompile_headers(xrAPI
    PRIVATE
    # stdafx.h
    stdafx_a.h
)

if (BUILD_SHARED_LIBS)
    install(TARGETS xrAPI LIBRARY
        DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    )
endif()
