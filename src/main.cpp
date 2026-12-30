#include <stdio.h>
#include <string.h>

#if defined(ATTO_SESSION_V1) && defined(__linux__) && defined(__x86_64__) && !defined(ATTO_TENANT_ONLY)
#define HOST_SESSION
extern "C" int atto_check_session_v1(int, const char *const *, char *, size_t) noexcept;
#endif

int main(int argc, char **argv) {
#ifdef HOST_SESSION
  if (argc > 1 && strcmp(argv[1], "--native-session-v1") == 0) {
    char plan[196];
    const char *args[7];
    if (argc != 7) return 1;
    for (int i = 0; i < 7; ++i) args[i] = argv[i];
    if (atto_check_session_v1(argc, args, plan, sizeof plan)) {
      fprintf(stderr, "ATTO-E-BACKEND-SESSION: rejected native session\n");
      return 1;
    }
    int n = printf(R"mlir(module {
  llvm.mlir.global internal constant @pkg("archive_store\00")
  llvm.mlir.global internal constant @sym("session_blocking\00")
  llvm.mlir.global internal constant @digest("%s\00")
  llvm.mlir.global internal constant @plan("%s\00")
  llvm.func @atto_native_launch_session(i32, !llvm.ptr, !llvm.ptr, !llvm.ptr, !llvm.ptr, !llvm.ptr) -> i32
  llvm.func @main(%%argc: i32, %%argv: !llvm.ptr) -> i32 {
    %%p = llvm.mlir.addressof @pkg : !llvm.ptr
    %%s = llvm.mlir.addressof @sym : !llvm.ptr
    %%d = llvm.mlir.addressof @digest : !llvm.ptr
    %%a = llvm.mlir.addressof @plan : !llvm.ptr
    %%r = llvm.call @atto_native_launch_session(%%argc, %%argv, %%p, %%s, %%d, %%a) : (i32, !llvm.ptr, !llvm.ptr, !llvm.ptr, !llvm.ptr, !llvm.ptr) -> i32
    llvm.return %%r : i32
  }
}
)mlir", argv[5], plan);
    return n < 0 || fflush(stdout) != 0;
  }
#endif
  if (argc == 2 && strcmp(argv[1], "--version") == 0) {
    printf("attoc-mlir %s\n", ATTO_VERSION);
    return 0;
  }
  fprintf(stderr, "ATTO-E-CAPABILITY-UNSUPPORTED: attoc-mlir does not support this request\n");
  return 2;
}
