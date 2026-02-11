add_executable(codelearnengine_tests
        unit/all_tests.cpp
        ../src/domain/Types.cpp
        ../src/domain/PromptBuilder.cpp
        ../src/domain/ReviewScoringPolicy.cpp
        ../src/infrastructure/ProviderParsers.cpp
        ../src/infrastructure/ProviderClient.cpp
        ../src/infrastructure/ModelDiscoveryService.cpp
        ../src/infrastructure/SettingsRepository.cpp
        ../src/presentation/SettingsController.cpp
        ../src/presentation/AppController.cpp
        ../src/presentation/ReviewController.cpp
        ../include/domain/Types.h
        ../include/domain/PromptBuilder.h
        ../include/domain/ReviewScoringPolicy.h
        ../include/infrastructure/ProviderParsers.h
        ../include/infrastructure/ProviderClient.h
        ../include/infrastructure/ModelDiscoveryService.h
        ../include/infrastructure/SettingsRepository.h
        ../include/presentation/SettingsController.h
        ../include/presentation/AppController.h
        ../include/presentation/ReviewController.h
)

set_target_properties(codelearnengine_tests PROPERTIES
        AUTOMOC ON
        AUTOUIC ON
        AUTORCC ON
)

target_include_directories(codelearnengine_tests
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(codelearnengine_tests
        PRIVATE
        Qt6::Core
        Qt6::Network
        Qt6::Test
        ${KEYCHAIN_TARGET}
)

add_test(NAME codelearnengine_tests COMMAND codelearnengine_tests)
