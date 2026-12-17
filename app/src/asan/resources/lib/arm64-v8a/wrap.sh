#!/system/bin/sh
# AddressSanitizer for the asan test build (NDK docs: "Address Sanitizer"):
# the runtime is preloaded into the app's process. Reports go to logcat
# (tag "AddressSanitizer", and the app's tombstone as abort_on_error=1 aborts).
HERE="$(cd "$(dirname "$0")" && pwd)"
export ASAN_OPTIONS=log_to_syslog=1:abort_on_error=1:detect_leaks=0:allow_user_segv_handler=1:detect_stack_use_after_return=1:malloc_context_size=30:print_stats=0
export LD_PRELOAD="$(ls "$HERE"/libclang_rt.asan-*-android.so)"
exec "$@"
