// uthread.c
#define _XOPEN_SOURCE 700
#include "uthread.h"
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>
#include <signal.h>
#include <sys/time.h>
#include <string.h>
#define MIN_STACK_SIZE (64 * 1024)
#define MAX_THREADS 100
#define QUANTUM_USEC 500 //타이머가 터질 간격 
static sigset_t timer_signal_set;//block할 시그널들을 저장
static int initialized_main = 0; 
static volatile sig_atomic_t in_scheduler = 0;//scheduler 재진입 방지
//ready queue
static thread_t *current = NULL;      // 현재 실행 중인 스레드
static thread_queue_t ready_queue;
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

// =========================
// internal helper prototypes
// =========================

// queue helpers
static void enqueue(thread_t *node, thread_queue_t *q);
static thread_t *dequeue(thread_queue_t *q);

// lifecycle helpers
static int allocate_tid(void);
static void cleanup_thread(thread_t *t);
static void reap_if_needed(void);
static int initialize_main(void);
static void thread_stub(void);

// preemption / timer helpers
static void preempt_disable(void);
static void preempt_enable(void);
static void timer_handler(int signo);
static int preempt_init(void);

// scheduler helpers
// must be called with preemption disabled
static void scheduler(void);
static void scheduler_terminate(void);
static void scheduler_block(void);
static void make_ready(thread_t *waiter);

// =========================
// internal helper implements
// =========================

//must be called with preemption disabled
static void enqueue(thread_t *node, thread_queue_t *q){
    node->next = NULL;//전에 남아있던 정보 제거
    if(q->tail == NULL){
        q->tail = node;
        q->head = node;
        return;
    }
    q->tail->next = node;
    q->tail = node;
}
static thread_t* dequeue(thread_queue_t *q){
    if(q->head == NULL){
        return NULL;
    }
    thread_t* retval = q->head;
   
    if(q->head->next == NULL){
        q->tail = NULL;
        q->head = NULL;
    }
    else q->head=q->head->next;

    retval->next = NULL;
    return retval;
}

//thread lifecycle helper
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
    preempt_init();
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

// =========================
// timer/premeetive
// =========================

static void preempt_disable(void){
    sigprocmask(SIG_BLOCK,&timer_signal_set,NULL);
}
static void preempt_enable(void){
    sigprocmask(SIG_UNBLOCK, &timer_signal_set, NULL);
}

static void timer_handler(int signo) {
    (void)signo;//unused
    if (in_scheduler) return;
    if (current == NULL) return;
    scheduler();
}
static int preempt_init(void) {
    sigemptyset(&timer_signal_set);
    // 우리가 막고/허용할 대상 시그널인 SIGVTALRM을 집합에 추가
    sigaddset(&timer_signal_set, SIGVTALRM);

    struct sigaction sa;// SIGVTALRM에 대한 동작(어떤 핸들러를 실행할지)을 등록할 구조체
    memset(&sa, 0, sizeof(sa));
    // SIGVTALRM이 도착했을 때 실행할 함수 등록
    sa.sa_handler = timer_handler;
    sigemptyset(&sa.sa_mask);// 핸들러 실행 중 추가로 block할 시그널 집합
    sa.sa_flags = SA_RESTART;// 시그널 때문에 중단된 일부 시스템 콜을 자동으로 재시작하도록 요청
    //성공하면 "SIGVTALRM이 오면 timer_handler를 실행"하게 됨
    if (sigaction(SIGVTALRM, &sa, NULL) == -1) {
        return -1;
    }

    struct itimerval timer;// 주기적 타이머의 시간 정보를 담는 구조체
    memset(&timer, 0, sizeof(timer));
    // 반복 주기 설정
    timer.it_interval.tv_sec = 0;
    timer.it_interval.tv_usec = QUANTUM_USEC;
    // 첫 번째 타이머가 언제 터질지 설정
    timer.it_value = timer.it_interval;
    // 가상 타이머 시작
    // ITIMER_VIRTUAL:이 프로세스가 실제 CPU를 사용 중일 때만 시간이 감소함
    if (setitimer(ITIMER_VIRTUAL, &timer, NULL) == -1) {
        return -1;
    }

    //preempt_enabled = 1;
    return 0;
}

// =========================
// scheduler / must be called with timer disabled
// =========================

//ready queue에 있는 다음 스레드를 스케쥴링
static void scheduler(void) {
    in_scheduler = 1;

    thread_t *old = current;
    thread_t *new = dequeue(&ready_queue);
    if (new == NULL) {
        in_scheduler = 0;
        return;
    }

    old->state = READY;
    enqueue(old, &ready_queue);
    new->state = RUNNING;
    current = new;

    in_scheduler = 0;
    if (swapcontext(&old->context, &new->context) == -1) {//새 문맥의 signal mask 따르므로 이 전에 enable 해야 할 필요 없음
        exit(1);
    }
}
static void scheduler_terminate(){
    in_scheduler=1;

    if(current->attr.detachable==0){//joinable
        thread_t* joiner = current->joiner;
        if(joiner!=NULL){
            joiner->state = READY;
            enqueue(joiner,&ready_queue);
        }
    }
     
    thread_t* old = current;
    old->state = TERMINATED;
    thread_t* next = dequeue(&ready_queue);//다음 순서로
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

    in_scheduler=0;
    if (setcontext(&next->context) == -1) {
        exit(1);
    }
}

static void scheduler_block(){
    in_scheduler = 1;

    thread_t *old = current;
    thread_t *new = dequeue(&ready_queue);
    
    if (new == NULL) {
        in_scheduler = 0;
        exit(1);
    }
    new->state = RUNNING;
    current = new;

    in_scheduler = 0;
    if (swapcontext(&old->context, &new->context) == -1) {
        exit(1);
    }
};

static void make_ready(thread_t* waiter){
    waiter->state = READY;
    enqueue(waiter,&ready_queue);
}


// =========================
// public api
// =========================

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

//새 스레드에 대한 tcb를 만들고 해당 스레드를 ready queue, tids에 삽입
int uthread_create(uthread_t *tid, uthread_attr_t *attr, void* (*func)(void *), void *arg) {
    if(tid==NULL || func == NULL)return -1;//입력 값 검증
    if(initialize_main()<0)return -1;
    
    thread_t *thread = calloc(1,sizeof(thread_t));
    if (thread == NULL) return -1;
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
    

    preempt_disable();
    int new_tid=allocate_tid();
    if(new_tid<0){//더이상 스레드 생성 불가능 
        preempt_enable();
        free(thread->stack);
        free(thread);
        return -1; 
    }
    thread->tid=new_tid;
    tids[new_tid]=thread;
    enqueue(thread,&ready_queue);
    preempt_enable();

    *tid = thread->tid;
    return 0;
}

//다음 스레드에게 프로세스를 양보
int uthread_yield(void) {
    if(initialize_main()<0)return -1;
    preempt_disable();
    scheduler();
    preempt_enable();
    return 0;
}

//스레드를 종료
int uthread_exit(void) {
    if(initialize_main()<0)return -1;
    preempt_disable();
    scheduler_terminate();
    preempt_enable();
    return -1;
}

//목표 스레드가 종료되었다면 메모리 회수,리턴값 기록 후 리턴
//목표 스레드가 실행중이라면 블럭 후 다음 스레드로 양보, 종료 후에 메모리 회수,리턴값 기록 후 리턴
int uthread_join(uthread_t tid,void **retval) {
    if(initialize_main()<0) return -1;
    if(tid>=MAX_THREADS) return -1;
    
    preempt_disable();
    thread_t* target_thread = tids[tid];
    if(target_thread==NULL) {
        preempt_enable();
        return -1;
    }
    if(target_thread == current){
        preempt_enable();
        return -1;
    }
    if (target_thread->attr.detachable){
        preempt_enable();
        return -1; //detachable이면 안됨
    }
    if(target_thread->joiner != NULL){
        preempt_enable();
        return -1;//하나의 스레드만 join가능
    }

    if(target_thread->state == TERMINATED){//스레드가 이미 종료된 상태
        if(retval!=NULL)*retval=target_thread->retval;
        cleanup_thread(target_thread);
        preempt_enable();
        return 0;
    }
    

    target_thread->joiner = current;
    current->state = BLOCKED;
    scheduler_block();

    if(retval!=NULL)*retval=target_thread->retval;
    preempt_disable();
    cleanup_thread(target_thread);
    preempt_enable();
    return 0;
}

int uthread_mutex_init(uthread_mutex_t* mutex){//성공시 0리턴
    if(initialize_main()<0)return -1;
    if(mutex==NULL)return -1;
    mutex->lock=0;
    mutex->owner=NULL;
    mutex->wait_queue.head=NULL;
    mutex->wait_queue.tail=NULL;
    return 0;
}

//lock을 소유하는 스레드가 없다면 lock소유 후 리턴
//lock이 이미 소유당한 상태라면 lock 대기 큐에 삽입 후, 현재 문맥에서 다음 문맥으로 전환
int uthread_mutex_lock(uthread_mutex_t* mutex){
    if(initialize_main()<0)return -1;
    if(mutex==NULL)return -1;
    if(mutex->owner == current) return -1;
    
    preempt_disable();
    if(mutex->lock==0){
        mutex->lock=1;
        mutex->owner = current;
        preempt_enable();
        return 0;
    }
    current->state = BLOCKED;
    enqueue(current,&mutex->wait_queue);
    scheduler_block();
    preempt_enable();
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

    preempt_disable();
    thread_t* waiter = dequeue(&mutex->wait_queue);
    if(waiter==NULL){//대기히는 스레드가 없을 시
        mutex->lock = 0;
        mutex->owner = NULL;
        preempt_enable();
        return 0;
    }
    mutex->owner = waiter;
    make_ready(waiter);
    preempt_enable();
    return 0;
}

int uthread_cond_init(uthread_cond_t *cond){
    if(initialize_main()<0)return -1;
    if (cond == NULL) return -1;
    cond->wait_queue.head=NULL;
    cond->wait_queue.tail=NULL;
    return 0;
}

int uthread_cond_wait(uthread_cond_t *cond, uthread_mutex_t *mutex){
    if(initialize_main()<0)return -1;
    if(cond==NULL||mutex==NULL) return -1;
    if(mutex->owner!=current) return -1;

    preempt_disable();
    //락 풀기
    thread_t* waiter = dequeue(&mutex->wait_queue);
    if(waiter==NULL){//대기히는 스레드가 없을 시
        mutex->lock = 0;
        mutex->owner = NULL;
    }
    else{
        mutex->owner = waiter;
        make_ready(waiter);
    }

    //현재 스레드 잠들 준비
    current->state = BLOCKED;
    enqueue(current,&cond->wait_queue);
    scheduler_block();
    
    //시그널 받아서 깨어났으며 현재 lock은 없는 상태
    preempt_enable();
    //락 획득까지 다시 잠들기
    return uthread_mutex_lock(mutex);
}

int uthread_cond_signal(uthread_cond_t *cond){
    if(initialize_main()<0)return -1;
    if (cond == NULL) return -1;

    preempt_disable();
    thread_t *waiter = dequeue(&cond->wait_queue);//하나의 스레드만 깨우기
    if (waiter == NULL) {
        preempt_enable();
        return 0;
    }
    make_ready(waiter);
    preempt_enable();
    return 0;
}
 
int uthread_cond_broadcast(uthread_cond_t *cond){
    if(initialize_main()<0)return -1;
    if (cond == NULL) return -1;
    preempt_disable();
    thread_t *waiter = dequeue(&cond->wait_queue);
    while(waiter!=NULL){//wait queue에 있는것들 다 깨우기
        make_ready(waiter);
        waiter = dequeue(&cond->wait_queue);
    }
    preempt_enable();
    return 0;
}
