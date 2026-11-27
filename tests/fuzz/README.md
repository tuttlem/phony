# Native-container fuzzing

Configure with Clang and `-DPHONY_BUILD_FUZZERS=ON`, then run:

```sh
ASAN_OPTIONS=detect_leaks=0 \
  out/build/fuzz/tests/fuzz/phony-asset-container-fuzz tests/fuzz/corpus
```

Leak detection is disabled only for the invocation because the sandbox's ptrace
policy prevents LeakSanitizer from completing. AddressSanitizer and
UndefinedBehaviorSanitizer remain active. Keep minimal malformed inputs in
`corpus/`; crashes found by the fuzzer should be minimized and retained there.
