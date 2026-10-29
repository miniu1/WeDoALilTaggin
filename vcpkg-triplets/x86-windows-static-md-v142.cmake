# Static libs, dynamic CRT, built with the oldest toolset the project uses
# (Debug configs are v142) so the libs link into both v142 and v145 builds.
set(VCPKG_TARGET_ARCHITECTURE x86)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_PLATFORM_TOOLSET v142)
