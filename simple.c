/*
 * 无栈协程示例 - 简化版（仅 task1 和 task2）
 * 
 * 编译: gcc -o simple simple.c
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
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "coroutine.h"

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

/* ========== 主函数 ========== */

int main(void) {
    srand(time(NULL));
    
    /* 创建并初始化 Task1 */
    task1_state_t task1_state = {
        .file_a = "tmp/a.txt",
        .file_b = "tmp/b.txt",
    };
    co_init(&task1_state.co);
    
    /* 创建并初始化 Task2 */
    task2_state_t task2_state = {
        .delay_seconds = 3 + rand() % 5,  /* 3-7秒随机延迟 */
    };
    co_init(&task2_state.co);
    
    printf("========== 开始运行 2 个任务 ==========\n");
    
    /* 简单的轮询调度器 */
    while (!co_is_finished(&task1_state.co) || !co_is_finished(&task2_state.co)) {
        if (!co_is_finished(&task1_state.co)) {
            task1_run(&task1_state);
        }
        
        if (!co_is_finished(&task2_state.co)) {
            task2_run(&task2_state);
        }
        
        /* 短暂休眠，避免 CPU 100% 占用 */
        usleep(10000);  /* 10ms */
    }
    
    printf("========== 所有任务已完成 ==========\n");
    
    return 0;
}
