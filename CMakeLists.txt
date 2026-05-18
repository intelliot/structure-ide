cmake_minimum_required(VERSION 3.21)

project(Structure VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql)
enable_testing()

add_executable(Structure MACOSX_BUNDLE
    resources.qrc
    src/main.cpp
    src/app/StructureApp.h
    src/app/StructureApp.cpp
    src/core/TestCase.h
    src/core/TestCase.cpp
    src/core/Problem.h
    src/core/Problem.cpp
    src/core/Attempt.h
    src/core/Attempt.cpp
    src/core/SolutionSnapshot.h
    src/core/SolutionSnapshot.cpp
    src/core/Session.h
    src/core/Session.cpp
    src/core/ReviewCard.h
    src/core/ReviewCard.cpp
    src/execution/CodeRunner.h
    src/execution/CppRunner.h
    src/execution/CppRunner.cpp
    src/execution/PythonRunner.h
    src/execution/PythonRunner.cpp
    src/execution/Sandbox.h
    src/execution/Sandbox.cpp
    src/ai/LocalLLMClient.h
    src/ai/LocalLLMClient.cpp
    src/ai/PromptBuilder.h
    src/ai/PromptBuilder.cpp
    src/ai/HintLadder.h
    src/ai/HintLadder.cpp
    src/ai/ComplexityAnalyzer.h
    src/ai/ComplexityAnalyzer.cpp
    src/ai/TutorEngine.h
    src/ai/TutorEngine.cpp
    src/storage/Database.h
    src/storage/Database.cpp
    src/storage/ProblemRepository.h
    src/storage/ProblemRepository.cpp
    src/storage/AttemptRepository.h
    src/storage/AttemptRepository.cpp
    src/storage/SolutionRepository.h
    src/storage/SolutionRepository.cpp
    src/storage/ReviewRepository.h
    src/storage/ReviewRepository.cpp
    src/analysis/StaticAnalyzer.h
    src/analysis/StaticAnalyzer.cpp
    src/analysis/TreeSitterAnalyzer.h
    src/analysis/TreeSitterAnalyzer.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/CustomProblemDialog.h
    src/ui/CustomProblemDialog.cpp
    src/ui/ProblemPanel.h
    src/ui/ProblemPanel.cpp
    src/ui/CodeEditor.h
    src/ui/CodeEditor.cpp
    src/ui/TestOutputPanel.h
    src/ui/TestOutputPanel.cpp
    src/ui/TutorPanel.h
    src/ui/TutorPanel.cpp
    src/ui/DashboardPanel.h
    src/ui/DashboardPanel.cpp
    src/ui/SettingsDialog.h
    src/ui/SettingsDialog.cpp
)

target_include_directories(Structure PRIVATE src)
target_link_libraries(Structure PRIVATE Qt6::Widgets Qt6::Network Qt6::Sql)

add_executable(StructureSmokeTests
    resources.qrc
    tests/smoke_tests.cpp
    src/core/TestCase.h
    src/core/TestCase.cpp
    src/core/Problem.h
    src/core/Problem.cpp
    src/core/Attempt.h
    src/core/SolutionSnapshot.h
    src/core/SolutionSnapshot.cpp
    src/core/ReviewCard.h
    src/execution/CodeRunner.h
    src/execution/CppRunner.h
    src/execution/CppRunner.cpp
    src/execution/PythonRunner.h
    src/execution/PythonRunner.cpp
    src/execution/Sandbox.h
    src/execution/Sandbox.cpp
    src/ai/PromptBuilder.h
    src/ai/PromptBuilder.cpp
    src/ai/HintLadder.h
    src/ai/HintLadder.cpp
    src/ai/ComplexityAnalyzer.h
    src/ai/ComplexityAnalyzer.cpp
    src/storage/Database.h
    src/storage/Database.cpp
    src/storage/ProblemRepository.h
    src/storage/ProblemRepository.cpp
    src/storage/AttemptRepository.h
    src/storage/AttemptRepository.cpp
    src/storage/SolutionRepository.h
    src/storage/SolutionRepository.cpp
    src/storage/ReviewRepository.h
    src/storage/ReviewRepository.cpp
    src/ui/ProblemPanel.h
    src/ui/ProblemPanel.cpp
    src/ui/CodeEditor.h
    src/ui/CodeEditor.cpp
    src/ui/TestOutputPanel.h
    src/ui/TestOutputPanel.cpp
    src/ui/TutorPanel.h
    src/ui/TutorPanel.cpp
    src/ui/DashboardPanel.h
    src/ui/DashboardPanel.cpp
)

target_include_directories(StructureSmokeTests PRIVATE src)
target_link_libraries(StructureSmokeTests PRIVATE Qt6::Widgets Qt6::Network Qt6::Sql)
add_test(NAME smoke COMMAND StructureSmokeTests)

add_custom_target(setup-local-llm
    COMMAND ${CMAKE_SOURCE_DIR}/scripts/setup-gemma4-local.sh
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Install/start Ollama and pull the selected Gemma 4 local model"
    VERBATIM
)

set_target_properties(Structure PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "Structure"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.local.structure"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
)
