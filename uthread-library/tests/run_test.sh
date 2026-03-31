#!/usr/bin/env bash

set -u # 정의되지 않은 변수를 사용하면 에러를 내게 한다.
PROJECT_DIR="${1:-.}" # 첫 번째 인자를 프로젝트 디렉토리로 사용한다, 인자를 안 주면 현재 디렉토리(.)를 사용한다.
TEST_SUITE_DIR="$(cd "$(dirname "$0")" && pwd)" # 현재 스크립트 파일이 들어있는 디렉토리로 이동 후 절대경로를 구한다.
TEST_DIR="$TEST_SUITE_DIR" # 테스트 소스 파일(.c)들이 들어있는 폴더
BUILD_DIR="$TEST_SUITE_DIR/.build"
# 컴파일 결과물과 실행 결과를 저장할 폴더
# 예:
#   실행 파일
#   표준출력(.out)
#   에러 로그(.err)
mkdir -p "$BUILD_DIR"
if [[ ! -f "$PROJECT_DIR/uthread.c" || ! -f "$PROJECT_DIR/uthread.h" ]]; then
  # 프로젝트 디렉토리 안에 필요한 파일이 없으면 사용법을 출력하고 종료한다.
  echo "usage: $0 /path/to/project"
  echo "expected files: uthread.c and uthread.h inside the project directory"
  exit 2
fi

CFLAGS="-Wall -Wextra -O0 -g" # gcc 컴파일 옵션
LDFLAGS="" # 링크 옵션

pass=0
fail=0
# 통과/실패 개수를 셀 변수

run_one() {
  # 테스트 하나를 빌드하고, 실행하고, 출력 비교까지 하는 함수

  local name="$1" # 첫 번째 인자: 테스트 이름
  local expected="$2" # 두 번째 인자: 기대 출력 문자열
  local exe="$BUILD_DIR/$name" # 만들어질 실행 파일 경로
  local src="$TEST_DIR/$name.c" # 테스트 소스 파일 경로
  local out="$BUILD_DIR/$name.out" # 프로그램 표준출력을 저장할 파일
  local err="$BUILD_DIR/$name.err" # 컴파일 에러 / 런타임 에러 로그를 저장할 파일

  # 컴파일
  printf "[BUILD] %s\n" "$name" # 빌드 시작 메시지

  if ! gcc $CFLAGS -I"$PROJECT_DIR" "$PROJECT_DIR/uthread.c" "$src" -o "$exe" $LDFLAGS >"$err" 2>&1; then
    #   -> 컴파일이 실패했을 때 아래 블록 실행
    printf "[FAIL ] %s (compile error)\n" "$name"
    cat "$err"
    fail=$((fail + 1))
    return
  fi

  #테스트 실행
  printf "[RUN  ] %s\n" "$name"
  # 실행 시작 메시지
  
  if ! "$exe" >"$out" 2>>"$err"; then
    # 테스트 실행 파일을 돌린다.
    printf "[FAIL ] %s (runtime error)\n" "$name"
    cat "$err"
    fail=$((fail + 1))
    return
  fi

  # 출력 결과와 테스트 결과 비교
  local actual
  actual="$(cat "$out")"
  # 실제 프로그램 출력 내용을 읽어서 actual 변수에 저장한다.
  if [[ "$actual" == "$expected" ]]; then
    # 실제 출력과 기대 출력이 정확히 같으면 통과
    printf "[PASS ] %s\n" "$name"
    pass=$((pass + 1))
  else
    # 다르면 실패
    printf "[FAIL ] %s (unexpected output)\n" "$name"
    printf -- '--- expected ---\n%s\n' "$expected"
    printf -- '--- actual ---\n%s\n' "$actual"
    fail=$((fail + 1))
  fi
}

# 아래부터는 실제 테스트를 하나씩 실행한다.
# run_one <테스트이름> <기대출력>

run_one test_create_no_auto_run $'MAIN_ONLY'
# create만 하고 yield를 안 하면 worker가 자동 실행되면 안 된다.
# 기대 출력: MAIN_ONLY
run_one test_basic_yield $'M0\nW1\nM1'
# 기본 yield 테스트
# main -> worker -> main 순서 확인
run_one test_round_robin $'M0\nA1\nA2\nM1\nB1\nB2\nM2'
# round-robin / context switch 테스트
# cooperative scheduling 흐름이 기대 순서대로 나오는지 확인
run_one test_join_retval $'WORKER\nJOINED 42'
# join과 retval 전달 테스트
run_one test_invalid_join $'-1 0 -1'
# 잘못된 join 동작 테스트
# 없는 tid / 정상 케이스 / self-join 등의 반환값 확인
run_one test_join_null_retval $'W\nDONE'
# retval 포인터를 NULL로 줘도 join이 동작하는지 확인

printf '\nSUMMARY: pass=%d fail=%d\n' "$pass" "$fail"
# 최종 통과/실패 개수 출력

if (( fail > 0 )); then
  # 하나라도 실패했으면 exit code 1로 종료
  exit 1
fi
