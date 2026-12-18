# Données binaires de l'interface (calques, sprites, polices). À inclure depuis le CMakeLists du plugin :
#   include(design/juce/PreMixAssets.cmake)
#   target_link_libraries(<cible_plugin> PRIVATE PreMixDesignAssets)
file(GLOB PREMIX_DESIGN_PNG   CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/../assets/*.png")
file(GLOB PREMIX_DESIGN_FONTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/../fonts/*.ttf")
juce_add_binary_data(PreMixDesignAssets SOURCES ${PREMIX_DESIGN_PNG} ${PREMIX_DESIGN_FONTS})
