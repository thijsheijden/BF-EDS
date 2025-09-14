include(CMakePackageConfigHelpers)

write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/BF_EDS_NCConfigVersion.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY AnyNewerVersion
)

configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BF_EDS_NCConfig.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/BF_EDS_NCConfig.cmake"
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/BF_EDS_NC
)

install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/BF_EDS_NCConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/BF_EDS_NCConfigVersion.cmake"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/BF_EDS_NC
)