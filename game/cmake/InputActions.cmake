find_package(Python3 REQUIRED COMPONENTS Interpreter)

function(check_input_python python result)
    execute_process(
        COMMAND "${python}" -c "import yaml; assert (6, 0, 3) <= tuple(map(int, yaml.__version__.split('.'))) < (7,)"
        RESULT_VARIABLE status ERROR_QUIET TIMEOUT 5)
    if(status STREQUAL "0")
        set(${result} TRUE PARENT_SCOPE)
    else()
        set(${result} FALSE PARENT_SCOPE)
    endif()
endfunction()

set(INPUT_PYTHON_EXECUTABLE "${Python3_EXECUTABLE}")
check_input_python("${INPUT_PYTHON_EXECUTABLE}" input_python_ready)
if(NOT input_python_ready)
    # An IDE can inherit a tool's virtualenv. Keep the selected interpreter for
    # other tools and look for PyYAML in the other interpreters on PATH.
    cmake_path(CONVERT "$ENV{PATH}" TO_CMAKE_PATH_LIST input_python_paths)
    list(APPEND input_python_paths ${CMAKE_SYSTEM_PROGRAM_PATH})
    list(REMOVE_DUPLICATES input_python_paths)
    get_filename_component(selected_python_dir "${Python3_EXECUTABLE}" DIRECTORY)
    list(REMOVE_ITEM input_python_paths "${selected_python_dir}")
    foreach(directory IN LISTS input_python_paths)
        unset(input_python_candidate CACHE)
        find_program(input_python_candidate NAMES python3 python PATHS "${directory}" NO_DEFAULT_PATH)
        if(input_python_candidate)
            check_input_python("${input_python_candidate}" input_python_ready)
            if(input_python_ready)
                set(INPUT_PYTHON_EXECUTABLE "${input_python_candidate}")
                message(STATUS "Input actions use ${INPUT_PYTHON_EXECUTABLE} for PyYAML")
                break()
            endif()
        endif()
    endforeach()
    unset(input_python_candidate CACHE)
endif()
if(NOT input_python_ready)
    message(FATAL_ERROR
        "Input generation needs PyYAML 6.0.3 or a later 6.x version. "
        "Install it with \"${Python3_EXECUTABLE}\" -m pip install -r "
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/requirements-input.txt "
        "or set Python3_EXECUTABLE to an interpreter that already has it.")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CANIS_PROJECT_CONFIG}")
execute_process(COMMAND "${INPUT_PYTHON_EXECUTABLE}" -c
    "import yaml,sys; print(yaml.safe_load(open(sys.argv[1])).get('inputAsset','project_settings/input.canis'))"
    "${CANIS_PROJECT_CONFIG}" OUTPUT_VARIABLE INPUT_ASSET_RELATIVE OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)
if(IS_ABSOLUTE "${INPUT_ASSET_RELATIVE}" OR INPUT_ASSET_RELATIVE MATCHES "(^|/)\\.\\.(/|$)")
    message(FATAL_ERROR "inputAsset must be a project-relative path without parent traversal")
endif()
set(INPUT_ASSET "${CMAKE_SOURCE_DIR}/${INPUT_ASSET_RELATIVE}")
set(INPUT_GENERATOR "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_input_actions.py")
set(INPUT_CATALOG "${CMAKE_SOURCE_DIR}/canis/include/Canis/InputControls.inl")
file(GLOB_RECURSE INPUT_STEAM_CONFIGS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/project_settings/steam/*.vdf" "${CMAKE_SOURCE_DIR}/project_settings/steam/*.canis")
set(INPUT_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/InputActions.generated.hpp")
set(INPUT_STAMP "${CMAKE_CURRENT_BINARY_DIR}/generated/input-actions.stamp")
get_filename_component(INPUT_ASSET_DIRECTORY "${INPUT_ASSET_RELATIVE}" DIRECTORY)
add_custom_command(OUTPUT "${INPUT_STAMP}"
    BYPRODUCTS "${INPUT_HEADER}"
    COMMAND "${INPUT_PYTHON_EXECUTABLE}" "${INPUT_GENERATOR}" --input "${INPUT_ASSET}"
        --catalog "${INPUT_CATALOG}" --output "${INPUT_HEADER}"
        --steam-dir "${CMAKE_CURRENT_BINARY_DIR}/generated/steam"
        --configurations "${CMAKE_SOURCE_DIR}/project_settings/steam/configurations.canis"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_BINARY_DIR}/generated/steam" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/project_settings/steam"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${INPUT_ASSET_DIRECTORY}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${INPUT_ASSET}" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${INPUT_ASSET_RELATIVE}"
    COMMAND "${CMAKE_COMMAND}" -E touch "${INPUT_STAMP}"
    DEPENDS "${INPUT_ASSET}" "${INPUT_GENERATOR}" "${INPUT_CATALOG}" "${CANIS_PROJECT_CONFIG}" ${INPUT_STEAM_CONFIGS}
    VERBATIM)
add_custom_target(GenerateInputActions DEPENDS "${INPUT_STAMP}")
if(BUILD_TESTING AND NOT CANIS_PLATFORM_WEB)
    add_test(NAME InputActionsGeneratorTests COMMAND "${INPUT_PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_input_generator.py")
    add_test(NAME InputActionsSteamOptionsTests COMMAND "${INPUT_PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_input_options.py")
endif()

if(CANIS_PLATFORM_WEB)
    target_link_options(${PROJECT_NAME} PRIVATE "SHELL:--preload-file ${INPUT_ASSET}@/${INPUT_ASSET_RELATIVE}")
    set_property(TARGET ${PROJECT_NAME} APPEND PROPERTY LINK_DEPENDS "${INPUT_ASSET}" "${CANIS_PROJECT_CONFIG}")
    add_dependencies(${PROJECT_NAME} GenerateInputActions)
endif()
