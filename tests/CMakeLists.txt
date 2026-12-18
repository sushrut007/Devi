add_executable(test_foundation
    unit/test_foundation.cpp
)
target_include_directories(test_foundation PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(test_foundation PRIVATE
    devi_core
    Qt6::Test
)
add_test(NAME unit_foundation COMMAND test_foundation)

add_executable(test_ui
    ui/test_ui.cpp
    "${CMAKE_SOURCE_DIR}/resources/resources.qrc"
)
target_include_directories(test_ui PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(test_ui PRIVATE
    devi_core
    devi_ui
    devi_uiplugin
    Qt6::Widgets
    Qt6::Test
)
add_test(NAME ui_rendering COMMAND test_ui)

add_executable(test_vanni_speech
    integration/test_vanni_speech.cpp
)
target_include_directories(test_vanni_speech PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(test_vanni_speech PRIVATE
    devi_core
    devi_voice
    Qt6::Test
)
devi_copy_speech_dlls(test_vanni_speech)
add_test(NAME integration_vanni_speech COMMAND test_vanni_speech)

add_executable(test_wakeword
    integration/test_wakeword.cpp
)
target_include_directories(test_wakeword PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(test_wakeword PRIVATE
    devi_core
    devi_voice
    Qt6::Test
)
devi_copy_speech_dlls(test_wakeword)
add_test(NAME integration_wakeword COMMAND test_wakeword)

add_executable(test_ai_providers
    integration/test_ai_providers.cpp
)
target_include_directories(test_ai_providers PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(test_ai_providers PRIVATE
    devi_core
    devi_ai
    Qt6::Test
)
add_test(NAME integration_ai_providers COMMAND test_ai_providers)

add_executable(test_screen_context
    integration/test_screen_context.cpp
)
target_include_directories(test_screen_context PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(test_screen_context PRIVATE
    devi_core
    devi_screen
    Qt6::Test
)
add_test(NAME integration_screen_context COMMAND test_screen_context)

add_executable(test_automation
    automation/test_automation.cpp
)
target_include_directories(test_automation PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(test_automation PRIVATE
    devi_core
    devi_automation
    Qt6::Widgets
    Qt6::Test
)
add_test(NAME automation_safety COMMAND test_automation)

add_executable(test_agent_pipeline
    integration/test_agent_pipeline.cpp
)
target_include_directories(test_agent_pipeline PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(test_agent_pipeline PRIVATE
    devi_core
    devi_agent
    Qt6::Test
)
add_test(NAME integration_agent_pipeline COMMAND test_agent_pipeline)
