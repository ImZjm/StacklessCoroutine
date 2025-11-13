/*
 * 无栈协程示例 - 单线程实现多任务并发
 * 
 * 编译: gcc -o main main.c
 * 运行前准备:
 *   touch /tmp/a.txt /tmp/b.txt
 *   > /tmp/a.txt  # 清空为0字节
 *   > /tmp/b.txt  # 清空为0字节
 * 
 * 测试:
 *   在另一个终端执行:
 *     echo "x" > /tmp/a.txt  # task1 会打印 hello-a
 *     echo "x" > /tmp/b.txt  # task1 会打印 hello-b
 *   同时 task2 会在随机延迟后打印 hello
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "coroutine.h"

/* ========== 辅助函数 ========== */

/* 获取文件大小 */
static long get_file_size(const char *filepath) {
    struct stat st;
    if (stat(filepath, &st) == 0) {
        return st.st_size;
    }
    return -1;
}

/* 获取当前时间戳(毫秒) */
static long long get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* ========== Task 1: 文件监控任务 ========== */

typedef struct {
    coroutine_t co;
    const char *file_a;
    const char *file_b;
} task1_state_t;

void task1_run(task1_state_t *state) {
    co_begin(&state->co);
    
    printf("[Task1] 开始运行，等待 %s 变为非空...\n", state->file_a);
    
    /* 等待 /tmp/a.txt 从 0 字节变为非 0 字节 */
    co_wait(&state->co, get_file_size(state->file_a) > 0);
    
    printf("hello-a\n");
    
    printf("[Task1] 等待 %s 变为非空...\n", state->file_b);
    
    /* 等待 /tmp/b.txt 从 0 字节变为非 0 字节 */
    co_wait(&state->co, get_file_size(state->file_b) > 0);
    
    printf("hello-b\n");
    
    printf("[Task1] 任务完成\n");
    
    co_end(&state->co);
}

/* ========== Task 2: 延迟打印任务 ========== */

typedef struct {
    coroutine_t co;
    long long start_time;
    int delay_seconds;
} task2_state_t;

void task2_run(task2_state_t *state) {
    co_begin(&state->co);
    
    /* 记录开始时间 */
    state->start_time = get_time_ms();
    printf("[Task2] 开始运行，将在 %d 秒后打印...\n", state->delay_seconds);
    
    /* 等待 N 秒（非阻塞） */
    co_wait(&state->co, 
            get_time_ms() - state->start_time >= state->delay_seconds * 1000LL);
    
    printf("hello\n");
    printf("[Task2] 任务完成\n");
    
    co_end(&state->co);
}

/* ========== Task 3 示例: 计数器任务（展示扩展性） ========== */

typedef struct {
    coroutine_t co;
    int counter;
    int max_count;
    long long last_time;
    int interval_ms;
} task3_state_t;

void task3_run(task3_state_t *state) {
    co_begin(&state->co);
    
    state->last_time = get_time_ms();
    printf("[Task3] 计数任务开始，每隔 %dms 打印一次，共 %d 次\n", 
           state->interval_ms, state->max_count);
    
    while (state->counter < state->max_count) {
        /* 等待指定时间间隔 */
        co_wait(&state->co, 
                get_time_ms() - state->last_time >= state->interval_ms);
        
        state->last_time = get_time_ms();
        printf("[Task3] Count: %d\n", ++state->counter);
        
        co_yield(&state->co);  /* 让出控制权 */
    }
    
    printf("[Task3] 任务完成\n");
    
    co_end(&state->co);
}

/* ========== 任务调度器 ========== */

typedef void (*task_func_t)(void *);

typedef struct {
    task_func_t func;
    void *state;
    coroutine_t *co;
} task_entry_t;

#define MAX_TASKS 16

typedef struct {
    task_entry_t tasks[MAX_TASKS];
    int task_count;
} scheduler_t;

/* 添加任务到调度器 */
void scheduler_add_task(scheduler_t *sched, task_func_t func, void *state, coroutine_t *co) {
    if (sched->task_count >= MAX_TASKS) {
        fprintf(stderr, "错误: 任务数量超过最大值 %d\n", MAX_TASKS);
        return;
    }
    
    task_entry_t *entry = &sched->tasks[sched->task_count++];
    entry->func = func;
    entry->state = state;
    entry->co = co;
}

/* 运行所有任务（轮询调度） */
void scheduler_run(scheduler_t *sched) {
    int active_tasks;
    
    printf("========== 调度器启动，共 %d 个任务 ==========\n", sched->task_count);
    
    do {
        active_tasks = 0;
        
        /* 轮询执行所有任务 */
        for (int i = 0; i < sched->task_count; i++) {
            task_entry_t *entry = &sched->tasks[i];
            
            if (!co_is_finished(entry->co)) {
                entry->func(entry->state);
                active_tasks++;
            }
        }
        
        /* 短暂休眠，避免 CPU 100% 占用 */
        if (active_tasks > 0) {
            usleep(10000);  /* 10ms */
        }
        
    } while (active_tasks > 0);
    
    printf("========== 所有任务已完成 ==========\n");
}

/* ========== 主函数 ========== */

int main(void) {
    srand(time(NULL));
    
    /* 初始化调度器 */
    scheduler_t scheduler = {0};
    
    /* 创建并初始化 Task1 */
    task1_state_t task1_state = {
        .file_a = "tmp/a.txt",
        .file_b = "tmp/b.txt",
    };
    co_init(&task1_state.co);
    scheduler_add_task(&scheduler, (task_func_t)task1_run, 
                       &task1_state, &task1_state.co);
    
    /* 创建并初始化 Task2 */
    task2_state_t task2_state = {
        .delay_seconds = 3 + rand() % 5,  /* 3-7秒随机延迟 */
    };
    co_init(&task2_state.co);
    scheduler_add_task(&scheduler, (task_func_t)task2_run, 
                       &task2_state, &task2_state.co);
    
    /* 创建并初始化 Task3（演示扩展性） */
    task3_state_t task3_state = {
        .counter = 0,
        .max_count = 10,
        .interval_ms = 500,  /* 每500ms打印一次 */
    };
    co_init(&task3_state.co);
    scheduler_add_task(&scheduler, (task_func_t)task3_run, 
                       &task3_state, &task3_state.co);
    
    /* 运行调度器 */
    scheduler_run(&scheduler);
    
    return 0;
}
