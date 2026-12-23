# Patch step of kosmickrisp.cmake (cmake -DkKosmicKrispRecipeDir=<dir> -DkKosmicKrispPatchHash=<hash>
# -P patch.cmake), run once in the fresh Mesa release source: adds the overlay CMakeLists.txt. Mesa's
# own files are not changed. kKosmicKrispPatchHash (of the two recipe files) is only part of the pin.
if(EXISTS "CMakeLists.txt")
    message(FATAL_ERROR "KosmicKrisp patch : the Mesa source has a CMakeLists.txt of its own now; review the overlay")
endif()
configure_file("${kKosmicKrispRecipeDir}/CMakeLists.txt" "CMakeLists.txt" COPYONLY)
