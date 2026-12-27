unity_dep = dependency('unity', native: true)

unity_sub = subproject('unity')

unity_gen = unity_sub.get_variable('gen_test_runner')

# Map test suite names to their C source files
tests = {
  'mem': {'src': 'mem_test.c', 'suite': 'mem', 'c_args': ['-fno-builtin']},
  'min-heap': {'src': 'min_heap_test.c', 'suite': 'collections'},
  'queue': {'src': 'queue_test.c', 'suite': 'collections'},
  'ring-buffer': {'src': 'ring_buffer_test.c', 'suite': 'collections'},
  'vector': {'src': 'vector_test.c', 'suite': 'collections'},
  'linked-list': {'src': 'linked_list_test.c', 'suite': 'collections'},
  'fixed-block-allocator': {'src': 'fb_test.c', 'suite': 'alloc'},
  'fit-first-allocator': {'src': 'ff_test.c', 'suite': 'alloc'},
  'arena-allocator': {'src': 'arena_test.c', 'suite': 'alloc'}
}

foreach name, info : tests
  runner_src = unity_gen.process(info['src'])

  exe = executable(
    name.underscorify(),
    [info['src'], runner_src],
    dependencies: [esplib_dep_native, unity_dep],
    c_args: info.get('c_args', []),
    native: true,
  )
  test(name, exe, suite: info.get('suite', 'default'))
endforeach

