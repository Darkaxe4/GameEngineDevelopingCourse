# Get all files
file(GLOB PRIVATE_FILES
	private/*.h
	private/*.cpp
)
file(GLOB PUBLIC_FILES
	public/*.h
)

# Add library
include(GenerateExportHeader)
add_library(AudioSystem SHARED)
generate_export_header(AudioSystem EXPORT_FILE_NAME export.h EXPORT_MACRO_NAME AUDIO_SYSTEM_API)

set_target_properties(AudioSystem PROPERTIES FOLDER "Engine")

# Wwise SDK
set(WWISESDK "$ENV{WWISESDK}" CACHE PATH "Wwise 2024.1.3.8749 SDK directory")

if (NOT WINDOWS OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
	message(FATAL_ERROR "AudioSystem requires Windows and MSVC x64")
endif()

if (NOT EXISTS "${WWISESDK}/include/AK/SoundEngine/Common/AkSoundEngine.h")
	message(FATAL_ERROR "Set WWISESDK to the Wwise SDK directory")
endif()

set(WWISE_PLATFORM "x64_vc170" CACHE STRING "Wwise Windows platform folder")
set(WWISE_LIB "${WWISESDK}/${WWISE_PLATFORM}")
set(SOUND_ENGINE "${WWISESDK}/samples/SoundEngine")

# Wwise low-level I/O
set(PLATFORM_PRIVATE_FILES)
foreach(IO_FILE
	AkFileLocationBase.cpp
	AkFilePackage.cpp
	AkFilePackageLUT.cpp
	AkGeneratedSoundBanksResolver.cpp
	AkMultipleFileLocation.cpp
	AkDefaultIOHookDeferred.cpp
)
	if (EXISTS "${SOUND_ENGINE}/Win32/${IO_FILE}")
		list(APPEND PLATFORM_PRIVATE_FILES "${SOUND_ENGINE}/Win32/${IO_FILE}")
	else()
		list(APPEND PLATFORM_PRIVATE_FILES "${SOUND_ENGINE}/Common/${IO_FILE}")
	endif()
endforeach()

set_source_files_properties(${PLATFORM_PRIVATE_FILES} PROPERTIES
	SKIP_PRECOMPILE_HEADERS ON
	COMPILE_OPTIONS "/W0"
)

# Wwise libraries
set(WWISE_LIBRARIES debug "${WWISE_LIB}/Debug/lib/CommunicationCentral.lib")

foreach(LIB
	AkSoundEngine
	AkMemoryMgr
	AkStreamMgr
	AkMusicEngine
	AkVorbisDecoder
	AkOpusDecoder
)
	list(APPEND WWISE_LIBRARIES
		debug "${WWISE_LIB}/Debug/lib/${LIB}.lib"
		optimized "${WWISE_LIB}/Release/lib/${LIB}.lib"
	)
endforeach()

foreach(LIB IN LISTS WWISE_LIBRARIES)
	if (LIB MATCHES "[.]lib$" AND NOT EXISTS "${LIB}")
		message(FATAL_ERROR "Missing Wwise library: ${LIB}")
	endif()
endforeach()

target_compile_definitions(AudioSystem
	PRIVATE
		AudioSystem_EXPORTS
		UNICODE
		_UNICODE
		NOMINMAX
		$<$<CONFIG:Release>:AK_OPTIMIZED>
)

# Set sources
target_sources(AudioSystem
	PRIVATE ${PRIVATE_FILES}
	PRIVATE ${PUBLIC_FILES}
	PRIVATE ${PLATFORM_PRIVATE_FILES}
)

# Include directories
target_include_directories(AudioSystem
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/public
	PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/private
)

target_include_directories(AudioSystem SYSTEM PRIVATE
	"${WWISESDK}/include"
	"${SOUND_ENGINE}/Common"
	"${SOUND_ENGINE}/Win32"
)

target_link_libraries(AudioSystem PRIVATE
	Core
	${WWISE_LIBRARIES}
	winmm
	ws2_32
	ole32
	avrt
	debug iphlpapi
)

target_precompile_headers(AudioSystem
	PRIVATE
		<unordered_map>
		<vector>
		<string>
		<cassert>
		<format>
		<functional>
		<thread>
		<mutex>
		<condition_variable>
		<tuple>
		<utility>
		<cstdint>
		<limits>
		<chrono>
		<filesystem>
		<bitset>
		<queue>
		<stack>
		<semaphore>
)