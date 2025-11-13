/*
 * 无栈协程实现 - 基于 Duff's Device 和 __LINE__ 宏
 * 参考: Simon Tatham's Coroutines in C 和 Adam Dunkels' Protothreads
 */

#ifndef COROUTINE_H
#define COROUTINE_H

#include <stdio.h>
#include <stdlib.h>

/* 协程状态 */
typedef struct {
    int state;      /* 当前执行位置 */
    int finished;   /* 是否已完成 */
} coroutine_t;

/* 初始化协程 */
#define co_init(co) do { (co)->state = 0; (co)->finished = 0; } while(0)

/* 协程开始 */
#define co_begin(co) \
    switch((co)->state) { case 0:

/* 协程结束 */
#define co_end(co) \
    } \
    (co)->finished = 1; \
    (co)->state = 0

/* 让出执行权 - 下次从这里继续 */
#define co_yield(co) \
    do { \
        (co)->state = __LINE__; \
        return; \
        case __LINE__:; \
    } while(0)

/* 等待条件满足 */
#define co_wait(co, condition) \
    do { \
        (co)->state = __LINE__; \
        case __LINE__: \
        if(!(condition)) return; \
    } while(0)

/* 判断协程是否已完成 */
#define co_is_finished(co) ((co)->finished)

#endif /* COROUTINE_H */
