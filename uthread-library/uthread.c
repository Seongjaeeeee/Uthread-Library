// uthread.c
#include "uthread.h"
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>
#define STACK_SIZE (64 * 1024)
#define MAX_THREADS 100
typedef struct thread thread_t;
//flag
static int next_tid = 1;
static int initialized_main = 0; 
//data structure
//queue
static thread_t *current = NULL;      // 현재 실행 중인 스레드
static thread_t *ready_head = NULL;   // ready queue head
static thread_t *ready_tail = NULL;   // ready queue tail
//thread info
static thread_t* tids[MAX_THREADS];//각각의 thread정보를 가지고 있는 배열
//type
typedef enum {
    READY,
    RUNNING,
    BLOCKED,
    TERMINATED
} thread_state_t;
struct thread {
    int tid;
    thread_state_t state;
    ucontext_t context;//현재 실행 문맥
    /*
    핵심 -> ucontext
    ucontext의 원래 목적은 “한 프로세스 안에서 사용자 수준에서 문맥을 저장하고 바꾸는 것
    getcontext()는 지금 실행 중인 흐름의 문맥을 저장하거나, 새 문맥을 만들기 위한 기본 틀을 준비하는 역할
    makecontext()는 그 문맥이 처음 활성화될 때 어떤 함수에서 시작할지 정하는 역할->새 출발점으로 만들어줌
    swapcontext(&prev->context, &next->context)는 현재 문맥을 저장하고 다음 문맥을 활성화
    */
    void *stack;//이 실행 흐름이 함수 호출할 때 쓸 스택
    thread_t *joiner;//기다리는 스레드
    void* (*start_routine)(void *);//실행 함수
    void *arg;
    void *retval;
    thread_t *next;//다음 실행될 스레드->큐의 일부로 작동
};

//function
static void enqueue(thread_t *tmp){
    tmp->next = NULL;//전에 남아있던 정보 제거
    if(ready_tail == NULL){
        ready_tail = tmp;
        ready_head = tmp;
        return;
    }
    ready_tail->next = tmp;
    ready_tail = tmp;
}
static thread_t* dequeue(){
    if(ready_head == NULL){
        return NULL;
    }
    thread_t* retval = ready_head;
    ready_head = ready_head->next;
    if(ready_head == NULL) ready_tail = NULL;
    
    retval->next = NULL;
    return retval;
}

// thread library start
//main 스레드를 위한 초기화(lazy)
//main 스레드를 현재 실행 스레드로 등록
int initialize_main(){
    thread_t *main_thread = malloc(sizeof(thread_t));
    if (main_thread == NULL) {
        return -1;//어케처리?
    }
    main_thread->tid = 0;
    main_thread->state = RUNNING;
    main_thread->stack = NULL;
    main_thread->joiner = NULL;
    main_thread->start_routine = NULL;
    main_thread->arg = NULL;
    main_thread->retval = NULL;
    main_thread->next = NULL;
    getcontext(&main_thread->context);

    tids[0] = main_thread;
    current = main_thread;
    initialized_main = 1;
    return 0;
}

//스레드 실행시 항상 이 래퍼함수를 통해 실행
//종료시에 exit 실행해 다른 스레드 실행,joiner 준비 등의 작업 보장
static void thread_stub(void) {
    void *ret = current->start_routine(current->arg);
    current->retval = ret;
    uthread_exit();
}

//성공시 tid, 실패시 -1리턴
//tcb를 만들며 새 문맥을 세팅(함수 등록, 스택 공간 등록 등)
//해당 스레드를 ready queue, tids에 삽입
int uthread_create(uthread_t *tid, void* (*func)(void *), void *arg) {
    if(!initialized_main){
        if(initialize_main()<0)return -1;
    }

    if(next_tid>=MAX_THREADS)return -1;
 
    thread_t *tcb = malloc(sizeof(thread_t));
    if (tcb == NULL) return -1;
    tcb->tid=next_tid++;
     
    tcb->state = READY;
    tcb->stack = malloc(STACK_SIZE);
    if (tcb->stack == NULL) {
        free(tcb);
        return -1;
    }
    tcb->joiner = NULL;
    tcb->start_routine = func;
    tcb->arg = arg;
    tcb->retval = NULL;
    tcb->next = NULL;

    getcontext(&tcb->context);//context등록
    tcb->context.uc_stack.ss_sp = tcb->stack;//이 context가 실행될 때 사용할 스택 영역의 시작 주소는 여기다
    tcb->context.uc_stack.ss_size = STACK_SIZE;
    tcb->context.uc_stack.ss_flags = 0;
    tcb->context.uc_link = NULL;

    makecontext(&tcb->context, thread_stub, 0);//이 context를 실제로 실행했을 때 시작할 함수 지정

    tids[tcb->tid]=tcb;
    enqueue(tcb);
    *tid = tcb->tid;
    return 0;
}
//다음 스레드에게 프로세스를 양보
void uthread_yield(void) {
    thread_t* old = current;
    thread_t* new = dequeue();
    if(new==NULL) return;

    enqueue(old);//새로 큐에 넣어서 대기상태
    old->state=READY;
    current = new;
    new->state=RUNNING;
    
    swapcontext(&old->context,&new->context);//여기서 새 문맥으로 전환
}
//스레드를 종료, joiner를 깨우고 다음 스레드가 존재한다면 다음 스레드 실행
void uthread_exit(void) {
    current->state = TERMINATED;
    thread_t* joiner = current->joiner;
    if(joiner!=NULL){
        joiner->state = READY;
        enqueue(current->joiner);
    }
    thread_t* next = dequeue();
    if(next==NULL){
        //다음으로 실행할 스레드가 없으므로 프로세스 종료, 모든 메모리 자동 회수
        exit(0);
    }
    next->state = RUNNING;
    current = next;
    setcontext(&next->context);
}

////성공시 0,실패시 -1
//목표 스레드가 종료되었다면 메모리 회수,리턴값 기록 후 리턴
//목표 스레드가 실행중이라면 블럭 후 다음 스레드로 양보, 종료 후에 메모리 회수,리턴값 기록 후 리턴
int uthread_join(uthread_t tid,void **retval) {
    if(tid>=MAX_THREADS||tid<0)return -1;
    thread_t* target_thread = tids[tid];
    if(target_thread==NULL) return -1;
    if (target_thread == current) return -1;
    if (target_thread->joiner != NULL) return -1;

    if(target_thread->state == TERMINATED){//이미 종료된 상태
        if(retval!=NULL)*retval=target_thread->retval;
        tids[tid]=NULL;
        free(target_thread->stack);//스택정리
        free(target_thread);
        return 0;
    }
    //다음 스레드로 제어권 넘기기
    thread_t* old = current; 
    thread_t* new = dequeue();
    if(new==NULL) return -1;
    
    old->state = BLOCKED;
    target_thread->joiner = old;
    current = new;
    new->state=RUNNING;
    swapcontext(&old->context,&new->context);
    
    if(retval!=NULL)*retval=target_thread->retval;
    tids[tid]=NULL;
    free(target_thread->stack);//스택정리
    free(target_thread);
    return 0;
}