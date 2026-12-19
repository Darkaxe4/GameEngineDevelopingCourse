include(GenerateExportHeader)
add_library(AudioSystem SHARED)
generate_export_header(AudioSystem EXPORT_FILE_NAME export.h EXPORT_MACRO_NAME AUDIO_SYSTEM_API)
set_target_properties(AudioSystem PROPERTIES FOLDER "Engine")
target_include_directories(AudioSystem PUBLIC public ${CMAKE_CURRENT_BINARY_DIR}/..)

set(WWISESDK "$ENV{WWISESDK}" CACHE PATH "Wwise 2024.1.3.8749 SDK directory")
if (NOT EXISTS "${WWISESDK}/include/AK/SoundEngine/Common/AkSoundEngine.h")
	message(FATAL_ERROR "Set WWISESDK to the SDK folder of Wwise 2024.1.3.8749")
endif()

if (NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
	message(FATAL_ERROR "AudioSystem requires MSVC x64 for Wwise")
endif()

set(SOUND_ENGINE "${WWISESDK}/samples/SoundEngine")
set(WWISE_PLATFORM "x64_vc170" CACHE STRING "Wwise Windows platform folder")
set(WWISE_LIB "${WWISESDK}/${WWISE_PLATFORM}")

# Use the SDK sample implementation for loose banks and streamed media.
set(IO_SOURCES)
foreach(IO_FILE
	AkFileLocationBase.cpp
	AkFilePackage.cpp
	AkFilePackageLUT.cpp
	AkGeneratedSoundBanksResolver.cpp
	AkMultipleFileLocation.cpp
	AkDefaultIOHookDeferred.cpp
)
	if (EXISTS "${SOUND_ENGINE}/Win32/${IO_FILE}")
		list(APPEND IO_SOURCES "${SOUND_ENGINE}/Win32/${IO_FILE}")
	elseif (EXISTS "${SOUND_ENGINE}/Common/${IO_FILE}")
		list(APPEND IO_SOURCES "${SOUND_ENGINE}/Common/${IO_FILE}")
	else()
		message(FATAL_ERROR "Missing Wwise SDK sample: ${IO_FILE} under ${SOUND_ENGINE}")
	endif()
endforeach()

target_sources(AudioSystem PRIVATE
	public/AudioManager.h
	private/AudioManager.cpp
	private/WwiseAudio.cpp
	${IO_SOURCES}
)
set_source_files_properties(${IO_SOURCES} PROPERTIES COMPILE_OPTIONS "/W0")
target_include_directories(AudioSystem SYSTEM PRIVATE
	"${WWISESDK}/include"
	"${SOUND_ENGINE}/Common"
	"${SOUND_ENGINE}/Win32"
)
target_compile_definitions(AudioSystem PRIVATE UNICODE _UNICODE NOMINMAX
	$<$<CONFIG:Release>:AK_OPTIMIZED>)
set(WWISE_LIBRARIES AkSoundEngine AkMemoryMgr AkStreamMgr AkMusicEngine AkVorbisDecoder AkOpusDecoder)
foreach(CONFIG Debug Release)
	set(CONFIG_LIBRARIES ${WWISE_LIBRARIES})
	if (CONFIG STREQUAL "Debug")
		list(APPEND CONFIG_LIBRARIES CommunicationCentral)
	endif()
	foreach(LIB IN LISTS CONFIG_LIBRARIES)
		set(FILE_PATH "${WWISE_LIB}/${CONFIG}/lib/${LIB}.lib")
		if (NOT EXISTS "${FILE_PATH}")
			message(FATAL_ERROR "Missing Wwise library: ${FILE_PATH}")
		endif()
		target_link_libraries(AudioSystem PRIVATE "$<$<CONFIG:${CONFIG}>:${FILE_PATH}>")
	endforeach()
endforeach()
target_link_libraries(AudioSystem PRIVATE winmm ws2_32 msacm32 dsound dxguid ole32 uuid avrt
	$<$<CONFIG:Debug>:iphlpapi>
)
