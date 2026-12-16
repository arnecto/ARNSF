# SPDX-License-Identifier: Apache-2.0
#
# Assertion termination tests (TECHNICAL_SPECIFICATION §10.4, M0-AC-12).
# One executable per assertion, no test framework, registered with WILL_FAIL.
# An executable whose assertion is inactive at the current ARNSF_ASSERT_LEVEL
# exits with 77, which CTest reports as skipped.

function(arnsf_add_termination_test name min_level)
    set(target arnsf_termination_${name})
    add_executable(${target} ${name}.cpp)
    target_link_libraries(${target} PRIVATE arnsf::core arnsf::math arnsf::geometry arnsf_test_support)
    target_compile_definitions(${target} PRIVATE ARNSF_TERMINATION_MIN_LEVEL=${min_level})
    arnsf_apply_build_flags(${target})
    add_test(NAME termination.${name} COMMAND ${target})
    set_tests_properties(termination.${name} PROPERTIES
        WILL_FAIL TRUE
        SKIP_RETURN_CODE 77
        TIMEOUT 30
        LABELS termination)
endfunction()

arnsf_add_termination_test(custom_handler_then_abort 1)
arnsf_add_termination_test(default_handler_abort 1)
arnsf_add_termination_test(euler_non_finite_angle 1)
arnsf_add_termination_test(euler_non_unit_quaternion 1)
arnsf_add_termination_test(euler_unlisted_order_from_euler 1)
arnsf_add_termination_test(euler_unlisted_order_from_quaternion 1)
arnsf_add_termination_test(expensive_assertion 2)
arnsf_add_termination_test(geometry_intersect_angular_tolerance_out_of_range 1)
arnsf_add_termination_test(geometry_intersect_coordinate_out_of_range 1)
arnsf_add_termination_test(geometry_intersect_triangle_out_of_range 1)
arnsf_add_termination_test(geometry_plane_degeneracy_out_of_range 1)
arnsf_add_termination_test(geometry_plane_query_non_finite_point 2)
arnsf_add_termination_test(geometry_query_invalid_segment 2)
arnsf_add_termination_test(geometry_query_non_finite_point 2)
arnsf_add_termination_test(geometry_query_non_finite_tolerance 2)
arnsf_add_termination_test(geometry_segment_pair_invalid_segment 2)
arnsf_add_termination_test(geometry_transformed_invalid_triangle 1)
arnsf_add_termination_test(geometry_triangle_query_non_finite_point 2)
arnsf_add_termination_test(geometry_transformed_non_unit_rotation 1)
arnsf_add_termination_test(geometry_transformed_plane_offset_out_of_range 1)
arnsf_add_termination_test(geometry_transformed_point_out_of_range 1)
arnsf_add_termination_test(geometry_transformed_translation_out_of_range 1)
arnsf_add_termination_test(matrix_index_out_of_range 1)
arnsf_add_termination_test(matrix3_inverse_non_finite 2)
arnsf_add_termination_test(matrix3_inverse_non_finite_float 2)
arnsf_add_termination_test(matrix3_inverse_subnormal_det 1)
arnsf_add_termination_test(matrix3_inverse_subnormal_det_float 1)
arnsf_add_termination_test(matrix4_column_index_out_of_range 1)
arnsf_add_termination_test(matrix4_from_rotation_non_unit 2)
arnsf_add_termination_test(matrix4_from_transform_non_unit 2)
arnsf_add_termination_test(matrix4_index_out_of_range 1)
arnsf_add_termination_test(matrix4_inverse_ill_conditioned 1)
arnsf_add_termination_test(matrix4_inverse_singular 1)
arnsf_add_termination_test(matrix4_inverse_zero 1)
arnsf_add_termination_test(matrix4_transform_direction_non_affine 1)
arnsf_add_termination_test(matrix4_transform_point_non_affine 1)
arnsf_add_termination_test(normalize_zero_vector 1)
arnsf_add_termination_test(normalize_zero_vector2 1)
arnsf_add_termination_test(normalize_zero_vector4 1)
arnsf_add_termination_test(stale_handle_slot_index 1)
