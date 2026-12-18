# Outil hors plugin : compile le processeur + la fenetre d'ANODE sous Linux, exporte des captures PNG et des sons de test
cmake_minimum_required(VERSION 3.22)
project(AnodeRender VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
add_subdirectory(${JUCE_DIR} JUCE)
set(W ${CMAKE_CURRENT_SOURCE_DIR}/../..)
juce_add_binary_data(AnodeAssets SOURCES
  ${W}/background.jpg ${W}/tubes_hot.jpg ${W}/tubes_bloom.png ${W}/tubes_red.png ${W}/power_on.png ${W}/vu_on.png ${W}/vu_mech_off.png ${W}/vu_mech_on.png ${W}/toggle_strip.png ${W}/nine_hands_logo.svg ${W}/anode_logo.svg ${W}/Inter-Medium.otf ${W}/Poppins-Medium.ttf ${W}/assets/fonts/Poppins-Regular.ttf ${W}/assets/fonts/Poppins-Bold.ttf)
juce_add_console_app(AnodeRender PRODUCT_NAME "AnodeRender")
target_sources(AnodeRender PRIVATE main.cpp ${W}/PluginProcessor.cpp ${W}/PluginEditor.cpp ${W}/WindowMinSize.cpp)
target_include_directories(AnodeRender PRIVATE ${W})
target_compile_definitions(AnodeRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0
  JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0 JucePlugin_Name="Anode" JucePlugin_Build_VST3=0
  JucePlugin_VersionString="2.0.8" JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(AnodeRender PRIVATE AnodeAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
