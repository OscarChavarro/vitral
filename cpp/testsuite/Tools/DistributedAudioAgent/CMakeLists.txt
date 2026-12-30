cmake_minimum_required(VERSION 3.16)
project(DistributedAudioAgent CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

# The libraries of the shared tree cpp/build: never a copy of them
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vitralSharedLibraries.cmake")
vitral_use_shared_libraries(base)

set(AGENT_INCLUDES
  "${CMAKE_CURRENT_LIST_DIR}/src"
  "${CMAKE_CURRENT_LIST_DIR}/../../../base/src/main"
)

add_executable(DistributedAudioAgent
  src/AudioAgent.cpp
  src/AudioAgentCommands.cpp
  src/AudioAgentOptions.cpp
  src/AudioDecoderTable.cpp
  src/DistributedAudioAgent.cpp
  src/LatencyMeter.cpp
  src/LoadedSound.cpp
  src/SoundFolder.cpp
  src/SoundSystemTable.cpp
  src/TimeStatistics.cpp
)
target_include_directories(DistributedAudioAgent PRIVATE ${AGENT_INCLUDES})
target_link_libraries(DistributedAudioAgent PRIVATE vitral_base)

add_executable(DistributedAudioAgentClient
  src/AgentClientListener.cpp
  src/AgentClientOptions.cpp
  src/DistributedAudioAgentClient.cpp
)
target_include_directories(DistributedAudioAgentClient PRIVATE ${AGENT_INCLUDES})
target_link_libraries(DistributedAudioAgentClient PRIVATE vitral_base)

# The parts that depend on a library of the platform. Each one is a module of
# Vitral with a class of a common interface (SoundSystem, AudioDecoder), and is
# in the agent when this computer has it, unless its option is OFF. The tables
# (src/SoundSystemTable.cpp, src/AudioDecoderTable.cpp) are the only sources that
# name them. A new sound system is one more line here and in its table.
function(agent_add_adapter name module)
  option(AGENT_WITH_${name} "Build the agent with the module ${module}" ON)
  set(_found FALSE)
  if(AGENT_WITH_${name})
    if(TARGET vitral_${module})
      set(_found TRUE)
    elseif(EXISTS "${VITRAL_SHARED_BUILD_DIR}/vitralExports/vitral_${module}.cmake")
      vitral_use_shared_libraries(${module})
      set(_found TRUE)
    endif()
  endif()
  if(_found)
    target_link_libraries(DistributedAudioAgent PRIVATE vitral_${module})
    target_compile_definitions(DistributedAudioAgent PRIVATE AGENT_WITH_${name})
  endif()
  message(STATUS "DistributedAudioAgent: ${module} ${_found}")
endfunction()

agent_add_adapter(ALSA alsa)
agent_add_adapter(MPG123 mpg123)
agent_add_adapter(VORBIS vorbis)
