cmake_minimum_required(VERSION 3.22)

project(AudioPlugins LANGUAGES C CXX)

add_subdirectory(JUCE EXCLUDE_FROM_ALL)
add_subdirectory(effect_plugins/PinkOceanPlateReverb)
