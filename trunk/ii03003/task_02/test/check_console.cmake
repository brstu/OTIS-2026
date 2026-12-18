set(input "${CMAKE_CURRENT_BINARY_DIR}/console_input.txt")
file(WRITE "${input}" "1\n\n\n\n\n\n4\n0\n")

foreach(coefficient IN ITEMS "0.7" "-1" "1.2")
    set(output_dir "console_results/${coefficient}")
    execute_process(
        COMMAND "${APP}" --no-open --steps 5 --linear-a "${coefficient}" --out "${output_dir}"
        INPUT_FILE "${input}"
        OUTPUT_VARIABLE output
        ERROR_VARIABLE errors
        RESULT_VARIABLE status
    )
    if(NOT status EQUAL 0 OR NOT errors STREQUAL "")
        message(FATAL_ERROR "Console run failed: ${status} ${errors}")
    endif()
    string(FIND "${output}" "Characteristic root z = ${coefficient}" root)
    string(FIND "${output}" "WARNING: Model 1.2" warning)
    string(FIND "${output}" "Input amplitude U" prompt)
    if(root LESS 0 OR prompt LESS 0 OR root GREATER_EQUAL prompt)
        message(FATAL_ERROR "Root was not reported before simulation: ${output}")
    endif()
    if(coefficient STREQUAL "0.7")
        if(NOT warning EQUAL -1)
            message(FATAL_ERROR "Stable coefficient unexpectedly triggered a warning")
        endif()
    elseif(warning LESS 0 OR warning GREATER_EQUAL prompt)
        message(FATAL_ERROR "Missing warning before simulation: ${output}")
    endif()
    if(NOT EXISTS "${output_dir}/model_1_2_step.csv")
        message(FATAL_ERROR "The simulation did not produce its CSV report")
    endif()
endforeach()

