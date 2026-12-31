add_library(crkwshout_core STATIC
  src/AudioRing.cpp
  src/ConnectionFactory.cpp
  src/EncoderFactory.cpp
  src/HttpClientFactory.cpp
  src/Json.cpp
  src/Language.cpp
  src/Mp3Encoder.cpp
  src/PieceCutter.cpp
  src/Resampler.cpp
  src/RetryPlan.cpp
  src/SettingsCodec.cpp
  src/SettingsValidator.cpp
  src/ShoutConnection.cpp
  src/ShoutLibrary.cpp
  src/Streamer.cpp
  src/Texts.cpp
  src/VorbisEncoder.cpp
  src/WebAddress.cpp
  src/WebConnection.cpp)
if(WIN32)
  target_sources(crkwshout_core PRIVATE src/WinHttpClient.cpp)
  target_link_libraries(crkwshout_core PRIVATE winhttp)
else()
  # Only its headers: the library is looked for when it is needed.
  find_package(CURL REQUIRED)
  target_sources(crkwshout_core PRIVATE src/CurlHttpClient.cpp)
  target_include_directories(crkwshout_core PRIVATE ${CURL_INCLUDE_DIRS})
  target_link_libraries(crkwshout_core PRIVATE ${CMAKE_DL_LIBS})
endif()

target_include_directories(crkwshout_core PUBLIC include)
target_link_libraries(crkwshout_core PRIVATE crkwshout_lame crkwshout_vorbis crkwshout_shout)
if(NOT WIN32)
  find_package(Threads REQUIRED)
  target_link_libraries(crkwshout_core PUBLIC Threads::Threads)
endif()
crkwshout_own_code(crkwshout_core)
