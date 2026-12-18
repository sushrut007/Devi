set(VANNI_DEPS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/include" CACHE INTERNAL "Vanni speech deps dir")

if(NOT EXISTS "${VANNI_DEPS_DIR}/whisper.lib")
    message(FATAL_ERROR "Missing Vanni speech dependencies under ${VANNI_DEPS_DIR}")
endif()

add_library(devi_speech STATIC
    AudioProcessing/AdaptiveProcessingManager.cpp
    AudioProcessing/AdvancedNoiseReduction.cpp
    AudioProcessing/MicrophoneResolver.cpp
    AudioProcessing/audioprocessor.cpp
    Injection/ExternalTextInjector.cpp
    Input/GlobalPushToTalkMonitor.cpp
    Input/HoldToTalkTracker.cpp
    Input/VaaniHotkey.cpp
    LanguageProcessing/AntiRepetitionManager.cpp
    LanguageProcessing/LanguageDetector.cpp
    LanguageProcessing/LanguageRules.cpp
    LanguageProcessing/MultilangPostProcessing.cpp
    LanguageProcessing/OptimizedPostProcessor.cpp
    Models/VaaniModelCatalog.cpp
    Models/VaaniModelDownloader.cpp
    SpeechRecognition/HoldUtteranceAssembler.cpp
    SpeechRecognition/SileroVad.cpp
    SpeechRecognition/SpeechSliceAssembler.cpp
    SpeechRecognition/VoiceActivityDetector.cpp
    SpeechRecognition/WhisperRecognizer.cpp
    SpeechRecognition/WhisperWorker.cpp
    SpeechRecognition/speechrecognitionmanager.cpp
    Utils/UnicodeKeystrokes.cpp
    Utils/VaaniColdStart.cpp
    Utils/VaaniLogging.cpp
    Utils/WhisperModelPaths.cpp
)

set_target_properties(devi_speech PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

target_compile_options(devi_speech PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W3 /utf-8>
)

target_include_directories(devi_speech PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${VANNI_DEPS_DIR}"
)

target_link_libraries(devi_speech PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    "${VANNI_DEPS_DIR}/whisper.lib"
    "${VANNI_DEPS_DIR}/ggml.lib"
    "${VANNI_DEPS_DIR}/portaudio_x64.lib"
    psapi
    ole32
    oleaut32
)

function(devi_copy_speech_dlls TARGET_NAME)
    foreach(_dll whisper.dll ggml.dll ggml-base.dll ggml-cpu.dll portaudio_x64.dll)
        if(EXISTS "${VANNI_DEPS_DIR}/${_dll}")
            add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${VANNI_DEPS_DIR}/${_dll}"
                    "$<TARGET_FILE_DIR:${TARGET_NAME}>"
                COMMENT "Copying ${_dll} for ${TARGET_NAME}")
        endif()
    endforeach()
endfunction()
