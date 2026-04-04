#!/usr/bin/env bash

# 정의되지 않은 변수를 쓰면 바로 에러를 내서 오타를 빨리 잡는다.
set -u

# 첫 번째 인자 또는 (.)를 프로젝트 폴더로 사용한다.
project_dir="${1:-.}"
# 이 스크립트 파일이 들어 있는 폴더의 절대경로를 구한다.
# 테스트 소스 파일(.c)들도 이 폴더 안에 있다고 가정한다.
script_dir="$(cd "$(dirname "$0")" && pwd)"
# 빌드 결과물을 저장할 폴더
build_dir="$script_dir/.build"
mkdir -p "$build_dir"

# 프로젝트 폴더 안에 필요한 파일이 있는지 확인한다.
if [[ ! -f "$project_dir/uthread.c" || ! -f "$project_dir/uthread.h" ]]; then
  echo "usage: $0 /path/to/project"
  echo "expected files: uthread.c and uthread.h inside the project directory"
  exit 2
fi

# gcc 컴파일 옵션
compiler_flags=(-Wall -Wextra -O0 -g)
# 링크 옵션
linker_flags=()
# 통과 / 실패 개수
passed_count=0
failed_count=0

run_test() {
  local test_name="$1"
  local expected_output="$2"

  local test_source_file="$script_dir/testcases/${test_name}.c"
  local executable_file="$build_dir/$test_name"
  local stdout_file="$build_dir/$test_name.out"
  local log_file="$build_dir/$test_name.err"

  # 컴파일
  printf "[BUILD] %s\n" "$test_name"

  if ! gcc "${compiler_flags[@]}" \
    -I "$project_dir"\
    "$project_dir/uthread.c" "$test_source_file" -o "$executable_file" "${linker_flags[@]}" \
    >"$log_file" 2>&1; then

    #명령 실패시 아래 코드 실행
    printf "[FAIL ] %s (compile error)\n" "$test_name"
    cat "$log_file"
    failed_count=$((failed_count + 1))
    return
  fi

  # 실행
  printf "[RUN  ] %s\n" "$test_name"

  if ! "$executable_file" >"$stdout_file" 2>>"$log_file"; then
    printf "[FAIL ] %s (runtime error)\n" "$test_name"
    cat "$log_file"
    failed_count=$((failed_count + 1))
    return
  fi

  # 3) 실제 출력 읽기
  local actual_output
  actual_output="$(cat "$stdout_file")"

  # 4) 기대 출력과 비교
  if [[ "$actual_output" == "$expected_output" ]]; then
    printf "[PASS ] %s\n" "$test_name"
    passed_count=$((passed_count + 1))
  else
    printf "[FAIL ] %s (unexpected output)\n" "$test_name"
    printf -- '--- expected ---\n%s\n' "$expected_output"
    printf -- '--- actual ---\n%s\n' "$actual_output"
    failed_count=$((failed_count + 1))
  fi
}

# 여기부터 실제 테스트 목록
#  run_test 테스트이름 기대출력

run_test test_create_no_auto_run $'MAIN_ONLY'
run_test test_yield_no_ready $'Y0\nY1 ret=0'
run_test test_basic_yield $'M0\nW1\nM1'
run_test test_round_robin $'M0\nA1\nB1\nM1\nA2\nB2\nM2'

run_test test_attr_api $'0 0 0 0'
run_test test_attr_invalid $'-1 -1 -1 -1 -1'
run_test test_create_invalid_args $'-1 -1'

run_test test_join_retval $'WORKER\nJOIN ret=0 value=42'
run_test test_join_null_retval $'W\nJOIN ret=0'
run_test test_join_invalid_self $'-1 -1'
run_test test_join_detached_fail $'-1'
run_test test_join_already_joined $'T1\nMAIN join=-1\nT2\nJ1 ret=0 val=7'
run_test test_join_finished_before_join $'W\nret=0 val=9'
run_test test_detached_reap_tid_reuse $'first=1 second=1'
run_test test_max_threads_limit $'ok=99 extra=-1'

run_test test_mutex_api_invalid $'-1 -1 -1'
run_test test_mutex_basic_sequence $'MAIN: start\nT1: before lock\nT1: acquired\nT2: before lock\nMAIN: after first yield\nT1: still holding\nT1: unlocked\nT2: acquired\nT2: unlocked\nMAIN: done'
run_test test_mutex_non_owner_unlock $'MAIN: start\nT1: lock ret=0\nT2: unlock ret=-1\nMAIN: after yield\nT1: unlock ret=0\nMAIN: done'
run_test test_mutex_self_lock $'MAIN: start\nT1: first lock ret=0\nT1: second lock ret=-1\nT1: unlock ret=0\nMAIN: after yield\nMAIN: done'
run_test test_mutex_counter $'MAIN: start\nT1: counter=1\nT2: counter=2\nMAIN: after first yield\nT1: counter=3\nT2: counter=4\nMAIN: final=4'

run_test test_cond_api_invalid $'-1 -1 -1 -1 -1'
run_test test_cond_wait_requires_owner $'-1'
run_test test_cond_signal_no_waiter $'0 0'
run_test test_cond_signal_one $'W:locked\nW:wait\nS:locked\nS:signal\nS:unlock\nW:resumed\nW:done'
run_test test_cond_broadcast_two $'W1:wait\nW2:wait\nB:broadcast\nW1:go\nW2:go'
run_test test_cond_wait_handoff_mutex_waiter $'A:locked\nB:before\nA:waiting\nB:acquired\nA:resumed'
# 마지막 요약 출력
printf '\nSUMMARY: pass=%d fail=%d\n' "$passed_count" "$failed_count"

# 실패가 하나라도 있으면 종료 코드를 1로 준다.
if (( failed_count > 0 )); then
  exit 1
fi