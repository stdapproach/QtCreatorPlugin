cmake_minimum_required(VERSION 3.20)

project(ManyTargets LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# A project with many executable targets for manual testing of the target filter plugin
# (the filterTarget plugin). The names are chosen to hit every matching rank, see README.md.
set(MANY_TARGETS
  # prefix / substring groups for the filter "alp"
  alpha
  alpha_server
  alpha_client
  alpine_linux
  app_alpha
  beta_alpha
  my_alpha_tool
  benchmark_alpha
  cli_alpha
  # upper / mixed case (the filter is case-insensitive)
  ALPHA_CAPS
  Alpha_Upper
  mixedCase_Alpha
  # "tool" and "app" groups
  tool_gamma
  tool_delta
  cli_tool
  app_beta
  app_gamma
  ui_app
  # shares single characters with many filters
  gamma_ray
  delta_force
  epsilon
  zeta_plus
  # tests, benchmarks, services
  unit_tests
  integration_tests
  test_runner
  bench_beta
  server_main
  client_main
  worker_a
  worker_b
  worker_c
  ui_designer
  # names that match almost nothing
  xyz
  zzz_unrelated
  name_with_digits_1
  name_with_digits_22
  a_very_long_target_name_to_check_that_long_names_are_elided_in_the_popup_list
)

foreach(name IN LISTS MANY_TARGETS)
  add_executable(${name} main.cpp)
  target_compile_definitions(${name} PRIVATE TARGET_NAME="${name}")
endforeach()
