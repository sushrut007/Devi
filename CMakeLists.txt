cmake_minimum_required(VERSION 3.20)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION.txt" DEVI_VERSION_RAW)
string(STRIP "${DEVI_VERSION_RAW}" DEVI_VERSION_STRING)

project(Devi VERSION ${DEVI_VERSION_STRING} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT WIN32)
    message(FATAL_ERROR "Devi primary target is Windows 10/11 64-bit.")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    Concurrent
    Sql
    Svg
    Quick
    QuickControls2
    QuickLayouts
    QuickDialogs2
    Test
    QuickTest
)

qt_standard_project_setup(REQUIRES 6.5)
if(COMMAND qt_policy)
    qt_policy(SET QTP0001 NEW)
    qt_policy(SET QTP0004 NEW)
endif()

add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)

if(MSVC)
    add_compile_options(/utf-8 /W4)
endif()

enable_testing()

# Extracted Vanni speech engine library (C++17, Qt-Widgets-free)
add_subdirectory(third_party/vanni_speech)

# Core foundation library (testable independently of UI)
add_library(devi_core STATIC
    src/core/AppPaths.cpp
    src/core/AppPaths.h
    src/core/Result.h
    src/logging/DeviLogger.cpp
    src/logging/DeviLogger.h
    src/config/SettingsStore.cpp
    src/config/SettingsStore.h
    src/security/CredentialStore.cpp
    src/security/CredentialStore.h
    src/storage/HistoryStore.cpp
    src/storage/HistoryStore.h
)

target_include_directories(devi_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(devi_core PUBLIC
    Qt6::Core
    Qt6::Sql
    advapi32
)

# Speech + Wake Word services
add_library(devi_voice STATIC
    src/speech/DeviSpeechService.cpp
    src/speech/DeviSpeechService.h
    src/wakeword/IWakeWordEngine.h
    src/wakeword/SapiWakeWordEngine.cpp
    src/wakeword/SapiWakeWordEngine.h
    src/wakeword/WakeWordManager.cpp
    src/wakeword/WakeWordManager.h
)

target_include_directories(devi_voice PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(devi_voice PUBLIC
    devi_core
    devi_speech
    ole32
    oleaut32
    sapi
)

# AI Providers library
add_library(devi_ai STATIC
    src/ai/AIProviderRegistry.cpp
    src/ai/AIProviderRegistry.h
    src/ai/AITypes.h
    src/ai/GeminiProvider.cpp
    src/ai/GeminiProvider.h
    src/ai/IAIProvider.h
    src/ai/OpenAICompatibleProvider.cpp
    src/ai/OpenAICompatibleProvider.h
)

target_include_directories(devi_ai PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(devi_ai PUBLIC
    devi_core
    Qt6::Network
)

# Screen capture & UIA inspection library
add_library(devi_screen STATIC
    src/screen/PrivacyGuard.cpp
    src/screen/PrivacyGuard.h
    src/screen/ScreenContextService.cpp
    src/screen/ScreenContextService.h
    src/screen/ScreenTypes.h
    src/screen/Win32ScreenCapture.cpp
    src/screen/Win32ScreenCapture.h
    src/screen/Win32UIAInspector.cpp
    src/screen/Win32UIAInspector.h
)

target_include_directories(devi_screen PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(devi_screen PUBLIC
    devi_core
    Qt6::Gui
    Qt6::Concurrent
    user32
    gdi32
    ole32
    oleaut32
    uiautomationcore
)

# Desktop Automation library
add_library(devi_automation STATIC
    src/automation/AutomationAction.cpp
    src/automation/AutomationAction.h
    src/automation/RiskClassifier.cpp
    src/automation/RiskClassifier.h
    src/automation/Win32AutomationEngine.cpp
    src/automation/Win32AutomationEngine.h
)

target_include_directories(devi_automation PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(devi_automation PUBLIC
    devi_core
    Qt6::Concurrent
    user32
    shell32
    ole32
    oleaut32
    uiautomationcore
)

# AI Agent Orchestration library
add_library(devi_agent STATIC
    src/agent/AgentOrchestrator.cpp
    src/agent/AgentOrchestrator.h
    src/agent/IntentRouter.cpp
    src/agent/IntentRouter.h
    src/agent/ToolRegistry.cpp
    src/agent/ToolRegistry.h
)

target_include_directories(devi_agent PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(devi_agent PUBLIC
    devi_core
    devi_ai
    devi_screen
    devi_automation
)

# UI presentation & viewmodel library (testable independently of main.cpp)
add_library(devi_ui STATIC
    src/ui/DeviIconProvider.cpp
    src/ui/DeviIconProvider.h
    src/ui/FloatingWindowHelper.cpp
    src/ui/FloatingWindowHelper.h
    src/ui/ThemeManager.cpp
    src/ui/ThemeManager.h
    src/ui/viewmodels/AppViewModel.cpp
    src/ui/viewmodels/AppViewModel.h
)

qt_add_qml_module(devi_ui
    URI DeviUI
    VERSION 1.0
    QML_FILES
        src/ui/qml/MainWindow.qml
        src/ui/qml/components/DeviIcon.qml
        src/ui/qml/components/SectionCard.qml
        src/ui/qml/components/DeviButton.qml
        src/ui/qml/components/DeviSwitch.qml
        src/ui/qml/components/StatusBadge.qml
        src/ui/qml/components/AudioWaveBar.qml
        src/ui/qml/pages/DashboardPage.qml
        src/ui/qml/pages/ConnectionsPage.qml
        src/ui/qml/pages/ProviderConfigPage.qml
        src/ui/qml/pages/VoiceSettingsPage.qml
        src/ui/qml/pages/AutomationSettingsPage.qml
        src/ui/qml/pages/PrivacyPage.qml
        src/ui/qml/pages/LanguagePage.qml
        src/ui/qml/pages/ModelsPage.qml
        src/ui/qml/pages/PreferencesPage.qml
        src/ui/qml/pages/HistoryPage.qml
        src/ui/qml/pages/AboutPage.qml
        src/ui/qml/overlays/SetupWizardDialog.qml
        src/ui/qml/overlays/FloatingAssistantWindow.qml
        src/ui/qml/overlays/VoiceSessionOverlay.qml
        src/ui/qml/overlays/AutomationApprovalDialog.qml
)

target_include_directories(devi_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(devi_ui PUBLIC DEVI_VERSION_STR="${DEVI_VERSION_STRING}")
target_link_libraries(devi_ui PUBLIC
    devi_core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickLayouts
    Qt6::QuickDialogs2
    Qt6::Svg
)

# Main Devi executable
qt_add_executable(Devi WIN32
    src/app/GlobalHotkeyManager.cpp
    src/app/GlobalHotkeyManager.h
    src/app/main.cpp
    src/app/SingleInstanceGuard.cpp
    src/app/SingleInstanceGuard.h
    src/app/TrayController.cpp
    src/app/TrayController.h
    resources/resources.qrc
    packaging/devi.rc
    packaging/devi.exe.manifest
)

target_include_directories(Devi PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(Devi PRIVATE DEVI_VERSION_STR="${DEVI_VERSION_STRING}")
target_link_libraries(Devi PRIVATE
    devi_core
    devi_voice
    devi_ai
    devi_screen
    devi_automation
    devi_agent
    devi_ui
    devi_uiplugin
    Qt6::Widgets
)

devi_copy_speech_dlls(Devi)

add_subdirectory(tests)
