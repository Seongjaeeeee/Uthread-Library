// uthread.c
#include "uthread.h"
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>
#define MIN_STACK_SIZE (64 * 1024)
#define MAX_THREADS 100

//flag
static int initialized_main = 0; 

//ready queue
static thread_t *current = NULL;      // 현재 실행 중인 스레드
static thread_t *ready_head = NULL;   // ready queue head
static thread_t *ready_tail = NULL;   // ready queue tail

//thread info
static thread_t* tids[MAX_THREADS];//각각의 thread정보를 가지고 있는 배열
static thread_t *reap_target = NULL;//지워져야하는놈

//type
typedef enum {
    READY,
    RUNNING,
    BLOCKED,
    TERMINATED
} thread_state_t;
struct thread {
    uthread_t tid;
    uthread_attr_t attr;
    thread_state_t state;
    ucontext_t context;//현재 실행 문맥
    void *stack;//이 실행 흐름이 함수 호출할 때 쓸 스택
    thread_t *joiner;//기다리는 스레드
    void* (*start_routine)(void *);//실행 함수
    void *arg;
    void *retval;
    thread_t *next;//다음 실행될 스레드->큐의 일부로 작동
};

//helper function
static void enqueue(thread_t *node, thread_t **head,thread_t **tail){
    node->next = NULL;//전에 남아있던 정보 제거
    if(*tail == NULL){
        *tail = node;
        *head = node;
        return;
    }
    (*tail)->next = node;
    *tail = node;
}
static thread_t* dequeue(thread_t** head,thread_t** tail){
    if(*head == NULL){
        return NULL;
    }
    thread_t* retval = *head;
   
    if((*head)->next == NULL){
        *tail = NULL;
        *head = NULL;
    }
    else *head=(*head)->next;

    retval->next = NULL;
    return retval;
}
static int allocate_tid(void) {
    for (int i = 1; i < MAX_THREADS; i++) {
        if (tids[i] == NULL) {
            return i;
        }
    }
    return -1; // 빈 자리 없음
}
static void cleanup_thread(thread_t *t) {
    if (t == NULL) return;
    tids[t->tid] = NULL;
    free(t->stack);
    free(t);
}
static void reap_if_needed(void) {
    if (reap_target != NULL) {
        thread_t *t = reap_target;
        reap_target = NULL;
        cleanup_thread(t);
    }
}
//main 스레드를 위한 초기화(lazy)및 현재 실행 스레드로 등록
static int initialize_main(){
    reap_if_needed();//들어올때마다 reap 체크
    if(initialized_main)return 0;
    thread_t *main_thread = calloc(1,sizeof(thread_t));
    if (main_thread == NULL) {
        return -1;
    }
    main_thread->tid = 0;
    main_thread->attr.detachable = 0;
    main_thread->attr.stack_size = 0;//유저가 할당한 스택 사이즈는 0
    main_thread->state = RUNNING;
    if (getcontext(&main_thread->context) == -1) {
        free(main_thread);
        return -1;
    }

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
    abort();//실행되면 안됨
}

// thread library
int uthread_attr_init(uthread_attr_t* attr){
    if (attr == NULL) return -1;
    attr->detachable=0;
    attr->stack_size=MIN_STACK_SIZE;
    return 0;
}
int uthread_attr_setdetachstate(uthread_attr_t *attr, int detachstate){
    if (attr == NULL) return -1;
    if (detachstate!=0&&detachstate!=1) return -1;
    attr->detachable=detachstate;
    return 0;
}
int uthread_attr_setstacksize(uthread_attr_t *attr,size_t stacksize){
    if(attr == NULL) return -1;
    if(stacksize<MIN_STACK_SIZE)return -1;
    attr->stack_size=stacksize;
    return 0;
}

//성공시 tid, 실패시 -1리턴
//tcb를 만들며 새 문맥을 세팅(함수 등록, 스택 공간 등록 등)
//해당 스레드를 ready queue, tids에 삽입
int uthread_create(uthread_t *tid, uthread_attr_t *attr, void* (*func)(void *), void *arg) {
    if(tid==NULL || func == NULL)return -1;//입력 값 검증
    if(initialize_main()<0)return -1;
    

    int new_tid=allocate_tid();
    if(new_tid<0)return -1;//더이상 스레드 생성 불가능  

    thread_t *thread = calloc(1,sizeof(thread_t));
    if (thread == NULL) return -1;
    thread->tid=new_tid;
    uthread_attr_t default_attr;
    if (attr == NULL) {
        if(uthread_attr_init(&default_attr)<0){
            free(thread);
            return -1;
        }
        attr = &default_attr;
    }
    thread->attr=*attr;
    if(thread->attr.stack_size<MIN_STACK_SIZE){
        free(thread);
        return -1;
    }
    thread->state = READY;
    thread->stack = malloc(thread->attr.stack_size);
    if (thread->stack == NULL) {
        free(thread);
        return -1;
    }
    thread->start_routine = func;
    thread->arg = arg;

    if (getcontext(&thread->context) == -1) {
        free(thread->stack);
        free(thread);
        return -1;
    }//context등록
    thread->context.uc_stack.ss_sp = thread->stack;//이 context가 실행될 때 사용할 스택 영역의 시작 주소는 여기다
    thread->context.uc_stack.ss_size = thread->attr.stack_size;
    thread->context.uc_stack.ss_flags = 0;
    thread->context.uc_link = NULL;

    makecontext(&thread->context, thread_stub, 0);//이 context를 실제로 실행했을 때 시작할 함수 지정

    tids[thread->tid]=thread;
    enqueue(thread,&ready_head,&ready_tail);
    *tid = thread->tid;
    return 0;
}

//다음 스레드에게 프로세스를 양보
int uthread_yield(void) {
    if(initialize_main()<0)return -1;

    thread_t* old = current;
    thread_t* new = dequeue(&ready_head,&ready_tail);
    if(new==NULL) return 0;//양보할 스레드가 존재하지 않음
    old->state=READY;
    enqueue(old,&ready_head,&ready_tail);

    current = new;
    new->state=RUNNING;
    
    if(swapcontext(&old->context,&new->context)==-1){
        exit(1);
    }//새 문맥으로 전환
    return 0;
}
//스레드를 종료, joiner를 깨우고 다음 스레드가 존재한다면 다음 스레드 실행
int uthread_exit(void) {
    if(initialize_main()<0)return -1;

    current->state = TERMINATED;

    if(current->attr.detachable==0){//joinable
        thread_t* joiner = current->joiner;
        if(joiner!=NULL){
            joiner->state = READY;
            enqueue(joiner,&ready_head,&ready_tail);
        }
    }
    thread_t* old = current;
    thread_t* next = dequeue(&ready_head,&ready_tail);//다음 순서로
    if (next == NULL) {
        exit(0);//메모리 다 삭제
    }
    next->state = RUNNING;
    current = next;

    if (old->attr.detachable == 1) {
        if(reap_target!=NULL){
            cleanup_thread(reap_target);
            reap_target = NULL;
        }
        reap_target = old;   // 지금은 못 치우고, 다음 안전한 시점에 치움
    }
    if (setcontext(&next->context) == -1) {
        exit(1);
    }
    return -1;
}

////성공시 0,실패시 -1
//목표 스레드가 종료되었다면 메모리 회수,리턴값 기록 후 리턴
//목표 스레드가 실행중이라면 블럭 후 다음 스레드로 양보, 종료 후에 메모리 회수,리턴값 기록 후 리턴
int uthread_join(uthread_t tid,void **retval) {
    if(initialize_main()<0) return -1;
    if(tid>=MAX_THREADS) return -1;

    thread_t* target_thread = tids[tid];
    if(target_thread==NULL) return -1;
    if(target_thread == current) return -1;
    if (target_thread->attr.detachable == 1) return -1; //detachable이면 안됨
    if(target_thread->joiner != NULL) return -1;//하나만 join가능

    if(target_thread->state == TERMINATED){//이미 종료된 상태
        if(retval!=NULL)*retval=target_thread->retval;
        cleanup_thread(target_thread);
        return 0;
    }
    //다음 스레드로 제어권 넘기기
    thread_t* old = current; 
    thread_t* new = dequeue(&ready_head,&ready_tail);
    if(new==NULL) return -1;
    old->state = BLOCKED;
    target_thread->joiner = old;
    current = new;
    new->state=RUNNING;
    if (swapcontext(&old->context, &new->context) == -1) {
        exit(1);
    }

    if(retval!=NULL)*retval=target_thread->retval;
    cleanup_thread(target_thread);
    return 0;
}

int uthread_mutex_init(uthread_mutex_t* mutex){//성공시 0리턴
    if(initialize_main()<0)return -1;
    if(mutex==NULL)return -1;
    mutex->lock=0;
    mutex->owner=NULL;
    mutex->wait_head=NULL;
    mutex->wait_tail=NULL;
    return 0;
}

//lock을 소유하는 스레드가 없다면 lock소유 후 리턴
//lock이 이미 소유당한 상태라면 lock 대기 큐에 삽입 후, 현재 문맥에서 다음 문맥으로 전환
int uthread_mutex_lock(uthread_mutex_t* mutex){
    if(initialize_main()<0)return -1;
    if(mutex==NULL)return -1;
    if(mutex->owner == current) return -1;
    
    if(mutex->lock==0){
        mutex->lock=1;
        mutex->owner = current;
        return 0;
    }
    
    thread_t *new = dequeue(&ready_head,&ready_tail);
    if(new==NULL) return -1;//no runnable thread
    new->state = RUNNING;
    
    thread_t *old = current;
    old->state = BLOCKED;
    enqueue(old,&mutex->wait_head,&mutex->wait_tail);

    current = new;
    if (swapcontext(&old->context, &new->context) == -1) {
        exit(1);
    }
    //handoff semantics
    //깨어난 스레드는 이미 lock을 양도받은 상태
    return 0;
}

//대기하는 스레드가 없으면 lock을 푼다
//대기하는 스레드가 있다면 레디큐로 이동하여 추후에 스케쥴링 될 수 있도록 한다
int uthread_mutex_unlock(uthread_mutex_t* mutex){
    if(initialize_main()<0)return -1;
    if(mutex==NULL)return -1;
    if(mutex->owner!=current)return -1;

    thread_t* waiter = dequeue(&mutex->wait_head,&mutex->wait_tail);
    if(waiter==NULL){//대기히는 스레드가 없을 시
        mutex->lock = 0;
        mutex->owner = NULL;
        return 0;
    }
   
    waiter->state = READY;
    mutex->owner = waiter;
    enqueue(waiter,&ready_head,&ready_tail);
    return 0;
}

int uthread_cond_init(uthread_cond_t *cond){
    if(initialize_main()<0)return -1;
    if (cond == NULL) return -1;
    cond->wait_head=NULL;
    cond->wait_tail=NULL;
    return 0;
}

int uthread_cond_wait(uthread_cond_t *cond, uthread_mutex_t *mutex){
    if(initialize_main()<0)return -1;
    if(cond==NULL||mutex==NULL) return -1;
    if(mutex->owner!=current) return -1;

    //락 풀기
    thread_t *new;//문맥 전환될 스레드
    thread_t* waiter = dequeue(&mutex->wait_head,&mutex->wait_tail);
    if(waiter==NULL){//대기히는 스레드가 없을 시
        new = dequeue(&ready_head,&ready_tail);
        if(new==NULL)return -1;//다음에 실행할 스레드 없을시 종료
        mutex->lock = 0;
        mutex->owner = NULL;
    }
    else{
        waiter->state = READY;
        mutex->owner = waiter;
        enqueue(waiter,&ready_head,&ready_tail);
        new = dequeue(&ready_head,&ready_tail);
    }

    //현재 스레드 잠들 준비
    thread_t* old = current;
    old->state = BLOCKED;
    enqueue(old,&cond->wait_head,&cond->wait_tail);
    new->state = RUNNING;
    current=new;
    if (swapcontext(&old->context, &new->context) == -1) {
        exit(1);
    }//잠들기
    
    //시그널 받아서 깨어났으며 현재 lock은 없는 상태
    
    //락 획득까지 다시 잠들기
    return uthread_mutex_lock(mutex);
}

int uthread_cond_signal(uthread_cond_t *cond){
    if(initialize_main()<0)return -1;
    if (cond == NULL) return -1;

    thread_t *wake = dequeue(&cond->wait_head, &cond->wait_tail);//하나의 스레드만 깨우기
    if (wake == NULL) return 0;

    wake->state = READY;
    enqueue(wake, &ready_head, &ready_tail);
    return 0;
}
 
int uthread_cond_broadcast(uthread_cond_t *cond){
    if(initialize_main()<0)return -1;
    if (cond == NULL) return -1;
    thread_t *wake = dequeue(&cond->wait_head, &cond->wait_tail);
    while(wake!=NULL){//wait queue에 있는것들 다 깨우기
        wake->state = READY;
        enqueue(wake, &ready_head, &ready_tail);
        wake = dequeue(&cond->wait_head, &cond->wait_tail);
    }
    return 0;
}
