find_package(Threads REQUIRED)

if(TARGET NoGraphicsAPI_linux_window)
    add_executable(test_presentation presentation_linux_test.cpp)
    NoGraphicsAPI_disable_exceptions(test_presentation)
    target_link_libraries(test_presentation PRIVATE NoGraphicsAPI_linux_window)
    add_test(NAME test_presentation COMMAND test_presentation)
    set_tests_properties(test_presentation PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
endif()

add_executable(test_shader_package shader_package_test.cpp)
NoGraphicsAPI_disable_exceptions(test_shader_package)
target_link_libraries(test_shader_package PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_shader_package COMMAND test_shader_package)

add_executable(test_shader_types shader_types_test.cpp)
NoGraphicsAPI_disable_exceptions(test_shader_types)
target_link_libraries(test_shader_types PRIVATE NoGraphicsAPIUtility::types)
add_test(NAME test_shader_types COMMAND test_shader_types)

add_executable(test_math math_test.cpp)
NoGraphicsAPI_disable_exceptions(test_math)
target_link_libraries(test_math PRIVATE NoGraphicsAPIUtility::math)
add_test(NAME test_math COMMAND test_math)

add_executable(test_allocators ../utility/tests/allocator_test.cpp)
NoGraphicsAPI_disable_exceptions(test_allocators)
target_link_libraries(test_allocators PRIVATE NoGraphicsAPIUtility::allocators Threads::Threads)
add_test(NAME test_allocators COMMAND test_allocators)

add_executable(test_buffer_address_map buffer_address_map_test.cpp)
NoGraphicsAPI_disable_exceptions(test_buffer_address_map)
target_compile_features(test_buffer_address_map PRIVATE cxx_std_20)
target_include_directories(test_buffer_address_map PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(test_buffer_address_map PRIVATE Threads::Threads)
add_test(NAME test_buffer_address_map COMMAND test_buffer_address_map)
set_tests_properties(test_buffer_address_map PROPERTIES TIMEOUT 60)

add_executable(test_upload_queue ../utility/tests/upload_queue_test.cpp)
NoGraphicsAPI_disable_exceptions(test_upload_queue)
target_link_libraries(test_upload_queue PRIVATE NoGraphicsAPIUtility::uploads)
set(upload_queue_shader ${CMAKE_CURRENT_SOURCE_DIR}/shaders/upload_queue.slang)
set(upload_queue_spv ${CMAKE_CURRENT_BINARY_DIR}/shaders/upload_queue.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})
NoGraphicsAPI_compile_slang(${upload_queue_spv} ${upload_queue_shader} computeMain compute DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/upload_queue_shared.h)
target_sources(test_upload_queue PRIVATE ${upload_queue_spv})
target_compile_definitions(test_upload_queue PRIVATE NOGRAPHICSAPI_UPLOAD_QUEUE_SPV_PATH="${upload_queue_spv}")
add_test(NAME test_upload_queue COMMAND test_upload_queue)
add_test(NAME test_upload_queue_families COMMAND test_upload_queue --queue-families)
set_tests_properties(test_upload_queue test_upload_queue_families PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "NoGraphicsAPI validation:")

add_executable(test_texture_upload_tiles texture_upload_tiles_test.cpp)
NoGraphicsAPI_disable_exceptions(test_texture_upload_tiles)
target_link_libraries(test_texture_upload_tiles PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_texture_upload_tiles COMMAND test_texture_upload_tiles)

if(WIN32)
    add_executable(test_math_win32_include math_win32_include_test.cpp)
    NoGraphicsAPI_disable_exceptions(test_math_win32_include)
    target_link_libraries(test_math_win32_include PRIVATE NoGraphicsAPIUtility::math)
    add_test(NAME test_math_win32_include COMMAND test_math_win32_include)
endif()

add_executable(test_api api_test.cpp)
NoGraphicsAPI_disable_exceptions(test_api)
target_link_libraries(test_api PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_api COMMAND test_api)

set(barrier_batch_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/barrier_batch.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})
NoGraphicsAPI_compile_slang(${barrier_batch_code} ${CMAKE_CURRENT_SOURCE_DIR}/barrier_batch.slang computeMain compute DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/barrier_batch_shared.h)
add_executable(test_barrier_batch barrier_batch_test.cpp ${barrier_batch_code})
NoGraphicsAPI_disable_exceptions(test_barrier_batch)
target_link_libraries(test_barrier_batch PRIVATE NoGraphicsAPI::NoGraphicsAPI NoGraphicsAPIUtility::types)
target_compile_definitions(test_barrier_batch PRIVATE NOGRAPHICSAPI_BARRIER_BATCH_PATH="${barrier_batch_code}")
add_test(NAME test_barrier_batch COMMAND test_barrier_batch)
set_tests_properties(test_barrier_batch PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

add_executable(test_command_context command_context_test.cpp)
NoGraphicsAPI_disable_exceptions(test_command_context)
target_link_libraries(test_command_context PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_command_context COMMAND test_command_context)

add_executable(test_timeline_retirement timeline_retirement_test.cpp)
NoGraphicsAPI_disable_exceptions(test_timeline_retirement)
target_link_libraries(test_timeline_retirement PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_timeline_retirement COMMAND test_timeline_retirement)
set_tests_properties(test_timeline_retirement PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

add_executable(test_placed_texture placed_texture_test.cpp)
NoGraphicsAPI_disable_exceptions(test_placed_texture)
target_link_libraries(test_placed_texture PRIVATE NoGraphicsAPIUtility::textures)
add_test(NAME test_placed_texture COMMAND test_placed_texture)

add_executable(test_multithreading multithreading_test.cpp)
NoGraphicsAPI_disable_exceptions(test_multithreading)
target_link_libraries(test_multithreading PRIVATE NoGraphicsAPI::NoGraphicsAPI Threads::Threads)

if(NOT APPLE)
    # Manual device-loss reproducer: no library implementation, shaders, or timestamp queries.
    add_executable(repro_queue_device_lost EXCLUDE_FROM_ALL repro_queue_device_lost.cpp)
    set_target_properties(repro_queue_device_lost PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/repro")
    NoGraphicsAPI_disable_exceptions(repro_queue_device_lost)
    target_compile_features(repro_queue_device_lost PRIVATE cxx_std_20)
    target_include_directories(repro_queue_device_lost PRIVATE ${PROJECT_SOURCE_DIR}/include)
    target_link_libraries(repro_queue_device_lost PRIVATE Vulkan::Vulkan Threads::Threads)
else()
    # Manual native timestamp diagnostic, excluded from normal builds and CTest.
    add_executable(repro_metal_render_timestamps EXCLUDE_FROM_ALL repro_metal_render_timestamps.mm)
    set_target_properties(repro_metal_render_timestamps PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/repro")
    NoGraphicsAPI_disable_exceptions(repro_metal_render_timestamps)
    target_compile_features(repro_metal_render_timestamps PRIVATE cxx_std_20)
    target_compile_options(repro_metal_render_timestamps PRIVATE -fno-objc-arc)
    target_include_directories(repro_metal_render_timestamps PRIVATE ${PROJECT_SOURCE_DIR}/include)
    target_link_libraries(repro_metal_render_timestamps PRIVATE "-framework Foundation" "-framework Metal")
endif()

add_test(NAME test_multithreading COMMAND test_multithreading)
add_test(NAME test_multiple_queues COMMAND test_multithreading --multiple-queues)
add_test(NAME test_queue_family_threads COMMAND test_multithreading --queue-families)

set_tests_properties(test_command_context test_placed_texture test_multithreading test_multiple_queues test_queue_family_threads PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

set(queue_family_spv ${CMAKE_CURRENT_BINARY_DIR}/shaders/queue_family.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})
NoGraphicsAPI_compile_slang(${queue_family_spv} ${CMAKE_CURRENT_SOURCE_DIR}/queue_family.slang computeMain compute DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/queue_family_shared.h)
add_executable(test_queue_families queue_family_test.cpp ${queue_family_spv})
NoGraphicsAPI_disable_exceptions(test_queue_families)
target_link_libraries(test_queue_families PRIVATE NoGraphicsAPI::NoGraphicsAPI NoGraphicsAPIUtility::types)
target_compile_definitions(test_queue_families PRIVATE NOGRAPHICSAPI_QUEUE_FAMILY_SPV="${queue_family_spv}")
add_test(NAME test_queue_families COMMAND test_queue_families)
add_test(NAME test_compute_queue COMMAND test_queue_families --compute)
add_test(NAME test_copy_queue COMMAND test_queue_families --copy)
set_tests_properties(test_queue_families test_compute_queue test_copy_queue PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

set(continuation_vertex_spv ${CMAKE_CURRENT_BINARY_DIR}/shaders/render_continuation.vert.${NOGRAPHICSAPI_SHADER_EXTENSION})
set(continuation_fragment_spv ${CMAKE_CURRENT_BINARY_DIR}/shaders/render_continuation.frag.${NOGRAPHICSAPI_SHADER_EXTENSION})
NoGraphicsAPI_compile_slang(${continuation_vertex_spv} ${CMAKE_CURRENT_SOURCE_DIR}/render_continuation.slang vertexMain vertex DESCRIPTOR_BUFFER_FALLBACK)
NoGraphicsAPI_compile_slang(${continuation_fragment_spv} ${CMAKE_CURRENT_SOURCE_DIR}/render_continuation.slang fragmentMain fragment DESCRIPTOR_BUFFER_FALLBACK)
add_executable(test_render_continuation render_continuation_test.cpp ${continuation_vertex_spv} ${continuation_fragment_spv})
NoGraphicsAPI_disable_exceptions(test_render_continuation)
target_link_libraries(test_render_continuation PRIVATE NoGraphicsAPI::NoGraphicsAPI Threads::Threads)
target_compile_definitions(test_render_continuation PRIVATE
    NOGRAPHICSAPI_CONTINUATION_VERTEX_SPV="${continuation_vertex_spv}"
    NOGRAPHICSAPI_CONTINUATION_FRAGMENT_SPV="${continuation_fragment_spv}")
add_test(NAME test_render_continuation COMMAND test_render_continuation)
set_tests_properties(test_render_continuation PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

add_executable(test_command_addresses command_addresses_test.cpp ${continuation_vertex_spv} ${continuation_fragment_spv})
NoGraphicsAPI_disable_exceptions(test_command_addresses)
target_link_libraries(test_command_addresses PRIVATE NoGraphicsAPI::NoGraphicsAPI)
target_compile_definitions(test_command_addresses PRIVATE
    NOGRAPHICSAPI_CONTINUATION_VERTEX_SPV="${continuation_vertex_spv}"
    NOGRAPHICSAPI_CONTINUATION_FRAGMENT_SPV="${continuation_fragment_spv}")
add_test(NAME test_command_addresses COMMAND test_command_addresses)
set_tests_properties(test_command_addresses PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

if(WIN32)
    add_executable(test_presentation presentation_test.cpp ${continuation_vertex_spv} ${continuation_fragment_spv})
    NoGraphicsAPI_disable_exceptions(test_presentation)
    target_link_libraries(test_presentation PRIVATE NoGraphicsAPI::NoGraphicsAPI)
    target_compile_definitions(test_presentation PRIVATE
        NOGRAPHICSAPI_CONTINUATION_VERTEX_SPV="${continuation_vertex_spv}"
        NOGRAPHICSAPI_CONTINUATION_FRAGMENT_SPV="${continuation_fragment_spv}")
    add_test(NAME test_presentation COMMAND test_presentation)
    add_test(NAME test_presentation_scrgb COMMAND test_presentation --scrgb)
    add_test(NAME test_presentation_color_space_switch COMMAND test_presentation --switch-color-space)
    add_test(NAME test_presentation_queue_families COMMAND test_presentation --queue-families)
    add_test(NAME test_presentation_vsync COMMAND test_presentation --switch-vsync)
    add_test(NAME test_presentation_interval COMMAND test_presentation --present-interval)
    set_tests_properties(test_presentation test_presentation_scrgb test_presentation_color_space_switch test_presentation_queue_families
        test_presentation_vsync test_presentation_interval PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "NoGraphicsAPI validation:")
endif()

add_executable(test_texture_copy texture_copy_test.cpp)
NoGraphicsAPI_disable_exceptions(test_texture_copy)
target_link_libraries(test_texture_copy PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_texture_copy COMMAND test_texture_copy)
set_tests_properties(test_texture_copy PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

add_executable(test_texture_alias texture_alias_test.cpp)
NoGraphicsAPI_disable_exceptions(test_texture_alias)
target_link_libraries(test_texture_alias PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_texture_alias COMMAND test_texture_alias)
set_tests_properties(test_texture_alias PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

add_executable(test_texture_views texture_views_test.cpp)
NoGraphicsAPI_disable_exceptions(test_texture_views)
target_link_libraries(test_texture_views PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_texture_views COMMAND test_texture_views)
set_tests_properties(test_texture_views PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

if(APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    add_executable(test_metal_resource_concurrency metal_resource_concurrency_test.cpp ${queue_family_spv})
    NoGraphicsAPI_disable_exceptions(test_metal_resource_concurrency)
    target_link_libraries(test_metal_resource_concurrency PRIVATE NoGraphicsAPI::NoGraphicsAPI NoGraphicsAPIUtility::types Threads::Threads)
    target_compile_definitions(test_metal_resource_concurrency PRIVATE NOGRAPHICSAPI_CONCURRENCY_SHADER="${queue_family_spv}")
    add_test(NAME test_metal_address_registry COMMAND test_metal_resource_concurrency registry)
    add_test(NAME test_metal_timestamp_concurrency COMMAND test_metal_resource_concurrency timestamps)
    add_test(NAME test_metal_descriptor_concurrency COMMAND test_metal_resource_concurrency descriptors)
    set_tests_properties(test_metal_address_registry test_metal_timestamp_concurrency test_metal_descriptor_concurrency PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 180 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"
        ENVIRONMENT "MTL_DEBUG_LAYER=1")
endif()

if(APPLE)
    function(NoGraphicsAPI_compile_metal_fixture output source)
        get_filename_component(output_dir "${output}" DIRECTORY)
        add_custom_command(
            OUTPUT ${output}
            BYPRODUCTS ${output}.air
            COMMAND ${CMAKE_COMMAND} -E make_directory ${output_dir}
            COMMAND ${NOGRAPHICSAPI_XCRUN} -sdk ${NOGRAPHICSAPI_METAL_SDK} metal -std=metal4.0
                -target ${NOGRAPHICSAPI_METAL_TARGET} -c ${source} -o ${output}.air
            COMMAND ${NOGRAPHICSAPI_XCRUN} -sdk ${NOGRAPHICSAPI_METAL_SDK} metallib ${output}.air -o ${output}
            DEPENDS ${source} ${ARGN}
            VERBATIM
            COMMENT "Compiling native Metal test fixture ${source}"
        )
    endfunction()

    set(metal_heap_shader ${CMAKE_CURRENT_BINARY_DIR}/shaders/metal_heap.metallib)
    set(metal_draw_shader ${CMAKE_CURRENT_BINARY_DIR}/shaders/metal_draw.metallib)
    set(metal_mesh_shader ${CMAKE_CURRENT_BINARY_DIR}/shaders/metal_mesh.metallib)
    NoGraphicsAPI_compile_metal_fixture(${metal_heap_shader} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/metal_heap.metal)
    NoGraphicsAPI_compile_metal_fixture(${metal_draw_shader} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/metal_draw.metal)
    NoGraphicsAPI_compile_metal_fixture(${metal_mesh_shader} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/metal_mesh.metal)
    set(metal_barrier_compute ${CMAKE_CURRENT_BINARY_DIR}/shaders/metal_barrier_compute.metallib)
    set(metal_barrier_graphics ${CMAKE_CURRENT_BINARY_DIR}/shaders/metal_barrier_graphics.metallib)
    NoGraphicsAPI_compile_metal_fixture(${metal_barrier_compute} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/metal_barrier_compute.metal
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders/metal_barrier_shared.h)
    NoGraphicsAPI_compile_metal_fixture(${metal_barrier_graphics} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/metal_barrier_graphics.metal
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders/metal_barrier_shared.h)
    add_executable(test_metal_barriers metal_barrier_test.cpp ${metal_barrier_compute} ${metal_barrier_graphics})
    NoGraphicsAPI_disable_exceptions(test_metal_barriers)
    target_link_libraries(test_metal_barriers PRIVATE NoGraphicsAPI::NoGraphicsAPI)
    target_compile_definitions(test_metal_barriers PRIVATE
        NOGRAPHICSAPI_METAL_BARRIER_COMPUTE="${metal_barrier_compute}" NOGRAPHICSAPI_METAL_BARRIER_GRAPHICS="${metal_barrier_graphics}")
    add_test(NAME test_metal_barriers COMMAND test_metal_barriers)
    add_test(NAME test_metal_barriers_timestamps COMMAND test_metal_barriers --timestamps)
    set_tests_properties(test_metal_barriers test_metal_barriers_timestamps PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

    add_executable(test_metal_encoder_batching metal_encoder_batching_test.mm ${metal_barrier_compute})
    NoGraphicsAPI_disable_exceptions(test_metal_encoder_batching)
    target_link_libraries(test_metal_encoder_batching PRIVATE NoGraphicsAPI::NoGraphicsAPI)
    target_compile_definitions(test_metal_encoder_batching PRIVATE NOGRAPHICSAPI_METAL_BARRIER_COMPUTE="${metal_barrier_compute}")
    add_test(NAME test_metal_encoder_batching COMMAND test_metal_encoder_batching)
    set_tests_properties(test_metal_encoder_batching PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60
        FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"
        ENVIRONMENT "MTL_DEBUG_LAYER=1;MTL_SHADER_VALIDATION=0")

    add_test(NAME test_metal_autorelease COMMAND test_command_context)
    set_tests_properties(test_metal_autorelease PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "MISSING POOLS:"
        ENVIRONMENT "OBJC_DEBUG_MISSING_POOLS=YES;MTL_DEBUG_LAYER=0;MTL_SHADER_VALIDATION=0")

    add_executable(test_metal_presentation metal_presentation_test.mm)
    NoGraphicsAPI_disable_exceptions(test_metal_presentation)
    target_compile_options(test_metal_presentation PRIVATE -fno-objc-arc)
    target_link_libraries(test_metal_presentation PRIVATE NoGraphicsAPI::NoGraphicsAPI)
    add_test(NAME test_metal_presentation COMMAND test_metal_presentation)

    add_executable(test_metal_backend metal_backend_test.cpp ${metal_heap_shader} ${metal_draw_shader})
    NoGraphicsAPI_disable_exceptions(test_metal_backend)
    target_link_libraries(test_metal_backend PRIVATE NoGraphicsAPI::NoGraphicsAPI)
    target_compile_definitions(test_metal_backend PRIVATE
        NOGRAPHICSAPI_METAL_HEAP_SHADER="${metal_heap_shader}" NOGRAPHICSAPI_METAL_DRAW_SHADER="${metal_draw_shader}")
    add_test(NAME test_metal_backend COMMAND test_metal_backend)
    set_tests_properties(test_metal_backend PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    add_executable(test_metal_mesh metal_mesh_test.cpp ${metal_mesh_shader})
    NoGraphicsAPI_disable_exceptions(test_metal_mesh)
    target_link_libraries(test_metal_mesh PRIVATE NoGraphicsAPI::NoGraphicsAPI)
    target_compile_definitions(test_metal_mesh PRIVATE NOGRAPHICSAPI_METAL_MESH_SHADER="${metal_mesh_shader}")
    add_test(NAME test_metal_mesh COMMAND test_metal_mesh)
    # Metal's GPU validator crashes on indirect mesh draws. Keep full coverage and validate direct draws separately.
    set_tests_properties(test_metal_mesh PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"
        ENVIRONMENT "MTL_SHADER_VALIDATION=0")
    add_test(NAME test_metal_mesh_validation COMMAND test_metal_mesh --direct-only)
    set_tests_properties(test_metal_mesh_validation PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"
        ENVIRONMENT "MTL_DEBUG_LAYER=1;MTL_SHADER_VALIDATION=1")
endif()

set(task_shader_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/task_shader.task.${NOGRAPHICSAPI_SHADER_EXTENSION})
set(task_mesh_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/task_mesh.mesh.${NOGRAPHICSAPI_SHADER_EXTENSION})
set(task_fragment_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/task_mesh.frag.${NOGRAPHICSAPI_SHADER_EXTENSION})
NoGraphicsAPI_compile_slang(${task_shader_code} ${CMAKE_CURRENT_SOURCE_DIR}/task_shader.slang taskMain amplification DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/task_shader_shared.h ${CMAKE_CURRENT_SOURCE_DIR}/task_shader_common.h)
NoGraphicsAPI_compile_slang(${task_mesh_code} ${CMAKE_CURRENT_SOURCE_DIR}/task_mesh.slang meshMain mesh DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/task_mesh_shared.h ${CMAKE_CURRENT_SOURCE_DIR}/task_shader_common.h)
NoGraphicsAPI_compile_slang(${task_fragment_code} ${CMAKE_CURRENT_SOURCE_DIR}/task_mesh.slang fragmentMain fragment DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/task_mesh_shared.h ${CMAKE_CURRENT_SOURCE_DIR}/task_shader_common.h)
add_executable(test_task_shader task_shader_test.cpp ${task_shader_code} ${task_mesh_code} ${task_fragment_code})
NoGraphicsAPI_disable_exceptions(test_task_shader)
target_link_libraries(test_task_shader PRIVATE NoGraphicsAPI::NoGraphicsAPI NoGraphicsAPIUtility::types)
target_compile_definitions(test_task_shader PRIVATE
    NOGRAPHICSAPI_TASK_TEST_TASK_SHADER="${task_shader_code}"
    NOGRAPHICSAPI_TASK_TEST_MESH_SHADER="${task_mesh_code}"
    NOGRAPHICSAPI_TASK_TEST_FRAGMENT_SHADER="${task_fragment_code}")
add_test(NAME test_task_shader COMMAND test_task_shader)
set_tests_properties(test_task_shader PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

if(APPLE)
    # The same MetalTools indirect-mesh validator failure affects Slang-generated task/mesh pipelines.
    set_tests_properties(test_task_shader PROPERTIES ENVIRONMENT "MTL_SHADER_VALIDATION=0")
    add_test(NAME test_task_shader_gpu_validation COMMAND test_task_shader --direct-only)
    set_tests_properties(test_task_shader_gpu_validation PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"
        ENVIRONMENT "MTL_DEBUG_LAYER=1;MTL_SHADER_VALIDATION=1")
endif()

set(root_data_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/root_data.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})
set(root_aligned_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/root_data_aligned.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})
set(root_generate_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/root_data_generate.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})
NoGraphicsAPI_compile_slang(${root_data_code} ${CMAKE_CURRENT_SOURCE_DIR}/root_data.slang computeMain compute DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/root_data_shared.h)
NoGraphicsAPI_compile_slang(${root_aligned_code} ${CMAKE_CURRENT_SOURCE_DIR}/root_data.slang computeMain compute DESCRIPTOR_BUFFER_FALLBACK
    DEFINES ROOT_DATA_ALIGNMENT=16 DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/root_data_shared.h)
NoGraphicsAPI_compile_slang(${root_generate_code} ${CMAKE_CURRENT_SOURCE_DIR}/root_data_generate.slang computeMain compute DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/root_data_generate_shared.h ${CMAKE_CURRENT_SOURCE_DIR}/root_data_shared.h)
add_executable(test_root_data root_data_test.cpp ${root_data_code} ${root_aligned_code} ${root_generate_code})
NoGraphicsAPI_disable_exceptions(test_root_data)
target_link_libraries(test_root_data PRIVATE NoGraphicsAPI::NoGraphicsAPI NoGraphicsAPIUtility::allocators)
target_compile_definitions(test_root_data PRIVATE NOGRAPHICSAPI_ROOT_DATA_PATH="${root_data_code}"
    NOGRAPHICSAPI_ROOT_GENERATE_PATH="${root_generate_code}")
add_test(NAME test_root_data COMMAND test_root_data)
add_test(NAME test_root_data_aligned COMMAND test_root_data ${root_aligned_code})
set_tests_properties(test_root_data test_root_data_aligned PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

set(root_storage16_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/root_storage16.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})
NoGraphicsAPI_compile_slang(${root_storage16_code} ${CMAKE_CURRENT_SOURCE_DIR}/root_storage16.slang computeMain compute DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/root_storage16_shared.h)
add_executable(test_root_storage16 root_storage16_test.cpp ${root_storage16_code})
NoGraphicsAPI_disable_exceptions(test_root_storage16)
target_link_libraries(test_root_storage16 PRIVATE NoGraphicsAPI::NoGraphicsAPI NoGraphicsAPIUtility::types)
target_compile_definitions(test_root_storage16 PRIVATE NOGRAPHICSAPI_ROOT_STORAGE16_PATH="${root_storage16_code}")
add_test(NAME test_root_storage16 COMMAND test_root_storage16)
set_tests_properties(test_root_storage16 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

set(shader_abi_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/shader_abi.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})
NoGraphicsAPI_compile_slang(${shader_abi_code} ${CMAKE_CURRENT_SOURCE_DIR}/shader_abi.slang computeMain compute DESCRIPTOR_BUFFER_FALLBACK
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shader_abi_shared.h)
add_executable(test_shader_abi shader_abi_test.cpp ${shader_abi_code})
NoGraphicsAPI_disable_exceptions(test_shader_abi)
target_link_libraries(test_shader_abi PRIVATE NoGraphicsAPI::NoGraphicsAPI NoGraphicsAPIUtility::types)
target_compile_definitions(test_shader_abi PRIVATE NOGRAPHICSAPI_SHADER_ABI_PATH="${shader_abi_code}")
add_test(NAME test_shader_abi COMMAND test_shader_abi)
set_tests_properties(test_shader_abi PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

if(NOT APPLE)
    # Compile Vulkan buffer commands separately so production selection prefers native address commands.
    add_library(NoGraphicsAPI_buffer_commands STATIC ${PROJECT_SOURCE_DIR}/${NoGraphicsAPI_backend_source})
    target_compile_features(NoGraphicsAPI_buffer_commands PUBLIC cxx_std_20)
    target_include_directories(NoGraphicsAPI_buffer_commands PUBLIC ${PROJECT_SOURCE_DIR}/include)
    get_target_property(backend_options NoGraphicsAPI COMPILE_OPTIONS)
    target_compile_options(NoGraphicsAPI_buffer_commands PRIVATE ${backend_options})
    get_target_property(backend_libraries NoGraphicsAPI LINK_LIBRARIES)
    target_link_libraries(NoGraphicsAPI_buffer_commands PRIVATE ${backend_libraries})
    target_compile_definitions(NoGraphicsAPI_buffer_commands PRIVATE
        NOGRAPHICSAPI_TEST_BUFFER_COMMANDS $<TARGET_PROPERTY:NoGraphicsAPI,COMPILE_DEFINITIONS>)

    set(buffer_command_tests test_barrier_batch test_command_addresses test_texture_copy test_texture_alias test_root_data test_task_shader test_render_continuation
        test_command_context test_timeline_retirement test_multithreading test_queue_families test_shader_abi)
    foreach(original IN LISTS buffer_command_tests)
        get_target_property(test_sources ${original} SOURCES)
        list(FILTER test_sources INCLUDE REGEX "\\.(cpp|mm)$")
        get_target_property(test_definitions ${original} COMPILE_DEFINITIONS)
        add_executable(${original}_buffer_commands ${test_sources})
        add_dependencies(${original}_buffer_commands ${original})
        target_link_libraries(${original}_buffer_commands PRIVATE NoGraphicsAPI_buffer_commands NoGraphicsAPIUtility::types Threads::Threads)
        if(test_definitions)
            target_compile_definitions(${original}_buffer_commands PRIVATE ${test_definitions})
        endif()
        get_target_property(test_options ${original} COMPILE_OPTIONS)
        if(test_options)
            target_compile_options(${original}_buffer_commands PRIVATE ${test_options})
        endif()
        if(original STREQUAL "test_root_data")
            target_sources(${original}_buffer_commands PRIVATE ${PROJECT_SOURCE_DIR}/utility/src/bump_allocator.cpp)
        endif()
        add_test(NAME ${original}_buffer_commands COMMAND ${original}_buffer_commands)
        set_tests_properties(${original}_buffer_commands PROPERTIES
            SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    endforeach()

    # Exercise descriptor buffers and core presentation even on a descriptor-heap device.
    add_library(NoGraphicsAPI_descriptor_buffer STATIC ${PROJECT_SOURCE_DIR}/${NoGraphicsAPI_backend_source})
    target_compile_features(NoGraphicsAPI_descriptor_buffer PUBLIC cxx_std_20)
    target_include_directories(NoGraphicsAPI_descriptor_buffer PUBLIC ${PROJECT_SOURCE_DIR}/include)
    get_target_property(backend_options NoGraphicsAPI COMPILE_OPTIONS)
    target_compile_options(NoGraphicsAPI_descriptor_buffer PRIVATE ${backend_options})
    get_target_property(backend_libraries NoGraphicsAPI LINK_LIBRARIES)
    target_link_libraries(NoGraphicsAPI_descriptor_buffer PRIVATE ${backend_libraries})
    target_compile_definitions(NoGraphicsAPI_descriptor_buffer PRIVATE
        NOGRAPHICSAPI_TEST_BUFFER_COMMANDS NOGRAPHICSAPI_TEST_DESCRIPTOR_BUFFER NOGRAPHICSAPI_TEST_LEGACY_PRESENTATION $<TARGET_PROPERTY:NoGraphicsAPI,COMPILE_DEFINITIONS>)

    set(descriptor_buffer_tests test_barrier_batch test_command_addresses test_texture_copy test_texture_alias test_root_data test_task_shader test_render_continuation
        test_command_context test_timeline_retirement test_multithreading test_queue_families test_shader_abi)
    list(APPEND descriptor_buffer_tests test_texture_views test_root_storage16)
    if(WIN32)
        list(APPEND descriptor_buffer_tests test_presentation)
    endif()
    foreach(original IN LISTS descriptor_buffer_tests)
        get_target_property(test_sources ${original} SOURCES)
        list(FILTER test_sources INCLUDE REGEX "\\.(cpp|mm)$")
        get_target_property(test_definitions ${original} COMPILE_DEFINITIONS)
        add_executable(${original}_descriptor_buffer ${test_sources})
        add_dependencies(${original}_descriptor_buffer ${original})
        target_link_libraries(${original}_descriptor_buffer PRIVATE NoGraphicsAPI_descriptor_buffer NoGraphicsAPIUtility::types Threads::Threads)
        if(test_definitions)
            target_compile_definitions(${original}_descriptor_buffer PRIVATE ${test_definitions})
        endif()
        get_target_property(test_options ${original} COMPILE_OPTIONS)
        if(test_options)
            target_compile_options(${original}_descriptor_buffer PRIVATE ${test_options})
        endif()
        if(original STREQUAL "test_root_data")
            target_sources(${original}_descriptor_buffer PRIVATE ${PROJECT_SOURCE_DIR}/utility/src/bump_allocator.cpp)
        endif()
        add_test(NAME ${original}_descriptor_buffer COMMAND ${original}_descriptor_buffer)
        set_tests_properties(${original}_descriptor_buffer PROPERTIES
            SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    endforeach()
    if(WIN32)
        add_library(NoGraphicsAPI_legacy_presentation STATIC ${PROJECT_SOURCE_DIR}/${NoGraphicsAPI_backend_source})
        target_compile_features(NoGraphicsAPI_legacy_presentation PUBLIC cxx_std_20)
        target_include_directories(NoGraphicsAPI_legacy_presentation PUBLIC ${PROJECT_SOURCE_DIR}/include)
        target_compile_options(NoGraphicsAPI_legacy_presentation PRIVATE ${backend_options})
        target_link_libraries(NoGraphicsAPI_legacy_presentation PRIVATE ${backend_libraries})
        target_compile_definitions(NoGraphicsAPI_legacy_presentation PRIVATE
            NOGRAPHICSAPI_TEST_LEGACY_PRESENTATION $<TARGET_PROPERTY:NoGraphicsAPI,COMPILE_DEFINITIONS>)
        add_executable(test_presentation_legacy presentation_test.cpp)
        add_dependencies(test_presentation_legacy test_presentation)
        NoGraphicsAPI_disable_exceptions(test_presentation_legacy)
        target_link_libraries(test_presentation_legacy PRIVATE NoGraphicsAPI_legacy_presentation)
        target_compile_definitions(test_presentation_legacy PRIVATE $<TARGET_PROPERTY:test_presentation,COMPILE_DEFINITIONS>)
        add_test(NAME test_presentation_legacy COMMAND test_presentation_legacy)
        add_test(NAME test_presentation_legacy_color_space_switch COMMAND test_presentation_legacy --switch-color-space)
        add_test(NAME test_presentation_legacy_vsync COMMAND test_presentation_legacy --switch-vsync)
        add_test(NAME test_presentation_descriptor_buffer_color_space_switch COMMAND test_presentation_descriptor_buffer --switch-color-space)
        set_tests_properties(test_presentation_legacy test_presentation_legacy_color_space_switch test_presentation_legacy_vsync
            test_presentation_descriptor_buffer_color_space_switch PROPERTIES
            SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    endif()
endif()

if(APPLE)
    add_test(NAME test_metal_presentation_triple COMMAND test_metal_presentation --triple)
    add_test(NAME test_metal_presentation_steam_overlay COMMAND test_metal_presentation --steam-overlay)
    add_test(NAME test_metal_presentation_steam_overlay_triple COMMAND test_metal_presentation --steam-overlay --triple)
    set_tests_properties(test_metal_presentation test_metal_presentation_triple
        test_metal_presentation_steam_overlay test_metal_presentation_steam_overlay_triple PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"
        ENVIRONMENT "MTL_DEBUG_LAYER=1;MTL_SHADER_VALIDATION=0")
endif()

if(APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    add_executable(test_metal_overlay_sync metal_overlay_sync_test.mm)
    NoGraphicsAPI_disable_exceptions(test_metal_overlay_sync)
    target_link_libraries(test_metal_overlay_sync PRIVATE NoGraphicsAPI::NoGraphicsAPI)
    add_test(NAME test_metal_overlay_sync COMMAND test_metal_overlay_sync)
    add_test(NAME test_metal_overlay_sync_draw COMMAND test_metal_overlay_sync --overlay)
    add_test(NAME test_metal_overlay_sync_commit COMMAND test_metal_overlay_sync --overlay-on-commit)
    set_tests_properties(test_metal_overlay_sync test_metal_overlay_sync_draw test_metal_overlay_sync_commit PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 15 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"
        ENVIRONMENT "MTL_DEBUG_LAYER=1;MTL_SHADER_VALIDATION=0")
endif()

if(APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    add_test(NAME test_metal_root_compiler COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/metal_root_test.py"
        "${NOGRAPHICSAPI_SLANGC}" "${CMAKE_CURRENT_BINARY_DIR}/metal-root-test" "${NOGRAPHICSAPI_METAL_SDK}" "${NOGRAPHICSAPI_METAL_TARGET}")
    set_tests_properties(test_metal_root_compiler PROPERTIES TIMEOUT 60)
endif()

if(NOT APPLE)
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    add_test(NAME test_shader_compiler COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/shader_compiler_test.py"
        "${NOGRAPHICSAPI_SLANGC}" "${NOGRAPHICSAPI_SPIRV_VAL}" "${CMAKE_CURRENT_BINARY_DIR}/compiler-test")
    set_tests_properties(test_shader_compiler PROPERTIES TIMEOUT 60)
    add_test(NAME test_shader_install COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/shader_install_test.py"
        "${CMAKE_COMMAND}" "${PROJECT_BINARY_DIR}" "$<CONFIG>" "${CMAKE_GENERATOR}" "${CMAKE_GENERATOR_PLATFORM}"
        "${NOGRAPHICSAPI_SLANGC}" "${NOGRAPHICSAPI_SPIRV_VAL}")
    set_tests_properties(test_shader_install PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
    add_executable(test_startup_failures startup_failures_test.cpp ${queue_family_spv} ${continuation_vertex_spv} ${continuation_fragment_spv})
    NoGraphicsAPI_disable_exceptions(test_startup_failures)
    target_compile_features(test_startup_failures PRIVATE cxx_std_20)
    target_include_directories(test_startup_failures PRIVATE ${PROJECT_SOURCE_DIR}/include)
    target_link_libraries(test_startup_failures PRIVATE Vulkan::Vulkan NoGraphicsAPIUtility::uploads NoGraphicsAPIUtility::textures)
    target_compile_definitions(test_startup_failures PRIVATE
        NOGRAPHICSAPI_FAILURE_COMPUTE="${queue_family_spv}"
        NOGRAPHICSAPI_FAILURE_VERTEX="${continuation_vertex_spv}"
        NOGRAPHICSAPI_FAILURE_FRAGMENT="${continuation_fragment_spv}")
    add_test(NAME test_startup_failures COMMAND test_startup_failures)
    set_tests_properties(test_startup_failures PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
endif()

# Shared shader outputs need one build owner before their independent test executables run custom commands.
get_property(test_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(target IN LISTS test_targets)
    get_target_property(sources ${target} SOURCES)
    foreach(source IN LISTS sources)
        if(source MATCHES "\\.${NOGRAPHICSAPI_SHADER_EXTENSION}$")
            string(MD5 shader_id "${source}")
            if(NOT TARGET test_shader_${shader_id})
                add_custom_target(test_shader_${shader_id} DEPENDS "${source}")
            endif()
            add_dependencies(${target} test_shader_${shader_id})
        endif()
    endforeach()
endforeach()
