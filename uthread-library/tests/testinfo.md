# uthread test suite
Usage:

```bash
./run_tests.sh /path/to/your/project
```

The project directory must contain:

- `uthread.c`
- `uthread.h`

## Included tests

- `test_create_no_auto_run`: `uthread_create()` alone should not run the worker.
- `test_basic_yield`: one worker should run after `uthread_yield()` and main should resume.
- `test_round_robin`: two workers should alternate with cooperative scheduling.
- `test_join_retval`: `uthread_join()` should block until completion and return the worker retval.
- `test_invalid_join`: invalid tid and self-join should fail.
- `test_join_null_retval`: `uthread_join(tid, NULL)` should succeed.

## Notes

- The expected output assumes a cooperative round-robin scheduler like the one you are building.
- If a test fails, check the `.build/` directory for the compiled binary, stdout, and stderr.

# 이 스크립트는 user-level thread 프로젝트를 자동으로 테스트한다.
# 사용법:
#   ./run_tests.sh /path/to/project
# 또는 프로젝트 폴더에서:
#   ./run_tests.sh
# 기대하는 프로젝트 파일:
#   uthread.c
#   uthread.h
# 스크립트가 하는 일:
# 1) 각 테스트 파일을 네 uthread.c와 함께 컴파일
# 2) 실행 결과를 파일에 저장
# 3) 기대 출력과 실제 출력을 비교
# 4) pass / fail 개수를 요약