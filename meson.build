project('arguments',
  'cpp',
  version: '0.1.0',
  default_options: [
    'cpp_std=c++26',
    'warning_level=3',
  ],
)

gtest_dep = dependency('gtest_main')

add_project_arguments('-freflection', language : 'cpp')

include_dir = include_directories('include')

arguments_dep = declare_dependency(
  include_directories: include_dir,
  compile_args: ['-freflection'],
)

meson.override_dependency('arguments', arguments_dep)

test_exe = executable('test_arguments',
  'test/test_arguments.cpp',
  dependencies: [arguments_dep, gtest_dep],
)

test('arguments', test_exe)
