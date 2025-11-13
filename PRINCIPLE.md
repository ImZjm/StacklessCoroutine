# 无栈协程原理详解

## 🎯 核心问题

题目要求：
1. ❌ 不能用多线程/多进程
2. ❌ 不能用 setjmp/longjmp
3. ❌ 不能用栈切换
4. ✅ 必须单线程实现多任务并发

## 💡 解决思路

### 传统方案的问题

#### 方案 1: 使用 sleep() - ❌ 会阻塞

```c
void task1() {
    // 等待文件变化...
    while (file_size == 0) {
        sleep(1);  // ❌ 阻塞！task2 无法运行
    }
}

void task2() {
    sleep(5);  // ❌ 阻塞！task1 无法运行
}
```

#### 方案 2: 状态机 - ✅ 可行但丑陋

```c
void task1() {
    static int state = 0;
    
    if (state == 0) {
        printf("步骤1\n");
        state = 1;
    } else if (state == 1) {
        if (condition_met) {
            printf("步骤2\n");
            state = 2;
        }
    } else if (state == 2) {
        // ...
    }
}
```

问题：代码流程不直观，难以维护。

### 我们的方案: Duff's Device + `__LINE__`

结合状态机的效率和顺序代码的可读性！

## 🔬 技术原理

### 第 1 步: Duff's Device 基础

Duff's Device 是 C 语言的一个巧妙技巧，利用了 `switch-case` 的特性：

```c
// case 标签可以出现在任何地方，包括循环内部！
switch (state) {
    case 0:
        printf("开始\n");
        // fall through
    case 1:
        printf("继续\n");
        // fall through
    case 2:
        printf("结束\n");
}
```

### 第 2 步: 实现 "返回并继续"

```c
void function() {
    static int state = 0;
    
    switch (state) {
        case 0:
            printf("第一次调用\n");
            state = 1;  // 保存状态
            return;     // 返回
        
        case 1:         // 下次从这里继续！
            printf("第二次调用\n");
            state = 2;
            return;
        
        case 2:
            printf("第三次调用\n");
    }
}

// 调用 3 次
function();  // 输出: 第一次调用
function();  // 输出: 第二次调用
function();  // 输出: 第三次调用
```

### 第 3 步: 使用 `__LINE__` 自动化

手动管理状态值太麻烦，`__LINE__` 宏会自动展开为当前行号：

```c
#define co_yield(co) \
    do { \
        (co)->state = __LINE__; \
        return; \
        case __LINE__:; \
    } while(0)
```

使用示例：

```c
void task() {
    static coroutine_t co = {0};
    
    switch (co.state) { case 0:  // co_begin
    
        printf("步骤1\n");
        
        // 展开为:
        // do {
        //     co.state = 42;  // __LINE__ = 42
        //     return;
        //     case 42:;
        // } while(0)
        co_yield(&co);
        
        printf("步骤2\n");
        
    }  // co_end
}
```

## 📊 执行流程图

### 示例代码

```c
typedef struct {
    coroutine_t co;
    int counter;
} task_state_t;

void task_run(task_state_t *s) {
    co_begin(&s->co);           // 行 5
    
    printf("Start\n");          // 行 7
    s->counter = 0;
    
    co_yield(&s->co);           // 行 10
    
    printf("Middle\n");         // 行 12
    s->counter++;
    
    co_wait(&s->co,             // 行 15
            s->counter >= 5);
    
    printf("End\n");            // 行 18
    
    co_end(&s->co);             // 行 20
}
```

### 执行流程

```
调用 1: state = 0
  ┌─────────────────────────────────┐
  │ switch(0) -> case 0:            │
  │   打印 "Start"                   │
  │   counter = 0                   │
  │   state = 10 (行10)             │
  │   return ─────────────────────► 返回调度器
  └─────────────────────────────────┘

调用 2: state = 10
  ┌─────────────────────────────────┐
  │ switch(10) -> case 10:          │
  │   打印 "Middle"                  │
  │   counter++ (现在 = 1)          │
  │   state = 15 (行15)             │
  │   检查: counter >= 5? NO        │
  │   return ─────────────────────► 返回调度器
  └─────────────────────────────────┘

调用 3: state = 15
  ┌─────────────────────────────────┐
  │ switch(15) -> case 15:          │
  │   检查: counter >= 5? NO        │
  │   return ─────────────────────► 返回调度器
  └─────────────────────────────────┘

... (多次调用，counter 在外部被修改)

调用 N: state = 15, counter = 5
  ┌─────────────────────────────────┐
  │ switch(15) -> case 15:          │
  │   检查: counter >= 5? YES ✓     │
  │   (不 return，继续执行)         │
  │   打印 "End"                     │
  │   finished = 1                  │
  └─────────────────────────────────┘
```

## 🔍 宏展开详解

### 原始代码

```c
void task(task_state_t *s) {
    co_begin(&s->co);
    
    printf("A\n");
    co_yield(&s->co);
    printf("B\n");
    
    co_end(&s->co);
}
```

### 宏定义

```c
#define co_begin(co) \
    switch((co)->state) { case 0:

#define co_yield(co) \
    do { \
        (co)->state = __LINE__; \
        return; \
        case __LINE__:; \
    } while(0)

#define co_end(co) \
    } \
    (co)->finished = 1; \
    (co)->state = 0
```

### 完全展开后

```c
void task(task_state_t *s) {
    switch(s->co.state) { 
        case 0:
    
        printf("A\n");
        
        do {
            s->co.state = 5;  // __LINE__ 在第 5 行
            return;
            case 5:;
        } while(0);
        
        printf("B\n");
    
    }
    s->co.finished = 1;
    s->co.state = 0;
}
```

### 等价的纯 C 代码（无宏）

```c
void task(task_state_t *s) {
    switch(s->co.state) {
        case 0:
            printf("A\n");
            s->co.state = 5;
            return;
        
        case 5:
            printf("B\n");
            s->co.finished = 1;
            s->co.state = 0;
    }
}
```

## 🎭 调度器工作原理

### 轮询调度

```c
while (有未完成的任务) {
    for (每个任务 task) {
        if (!task.finished) {
            task.run(&task.state);  // 执行一次，遇到 yield 会返回
        }
    }
    usleep(10000);  // 休眠 10ms，避免 CPU 100%
}
```

### 时序图

```
时间轴 ───────────────────────────────────►

调度器: │──┐  ┌──┐  ┌──┐  ┌──┐  ┌──┐
        │  │  │  │  │  │  │  │  │  │
Task1:     └──┘     └──┘     └──┘
            ↑        ↑        ↑
            yield    yield    yield

Task2:        └──┘     └──┘     └──┘
               ↑        ↑        ↑
               yield    yield    yield

说明:
- 调度器依次调用 task1_run(), task2_run()
- 每个任务执行到 co_yield/co_wait 就返回
- 调度器继续下一个任务
- 循环往复，直到所有任务完成
```

## 🧮 内存分析

### 协程状态结构

```c
typedef struct {
    int state;      // 4 字节 - 保存当前执行位置
    int finished;   // 4 字节 - 是否完成
} coroutine_t;      // 总共 8 字节
```

### 对比

| 方案 | 每个任务内存 | 10 个任务 |
|------|------------|----------|
| 线程 | ~8KB (栈) | ~80KB |
| 本方案 | 8 字节 + 任务状态 | < 1KB |

节省 **99%** 的内存！

## ⚙️ 为什么局部变量会丢失？

### 问题代码

```c
void task(task_state_t *s) {
    co_begin(&s->co);
    
    int temp = 10;  // 栈上的局部变量
    
    co_yield(&s->co);  // 返回！temp 所在的栈帧被销毁
    
    printf("%d\n", temp);  // ❌ temp 已经不存在了！
    
    co_end(&s->co);
}
```

### 原因

```
第一次调用:
┌───────────────────┐
│ 栈帧              │
│  - temp = 10     │ ← 创建局部变量
│  - state = X     │
└───────────────────┘
       ↓
    return  ───► 栈帧被销毁！temp 消失

第二次调用:
┌───────────────────┐
│ 新的栈帧          │
│  - temp = ???    │ ← 未初始化的垃圾值
│  - state = X     │
└───────────────────┘
```

### 解决方法

将数据存储在 **堆** 或 **静态区域**（状态结构）：

```c
typedef struct {
    coroutine_t co;
    int temp;  // 存在堆上，不会消失
} task_state_t;

void task(task_state_t *s) {
    co_begin(&s->co);
    
    s->temp = 10;  // ✓ 安全
    
    co_yield(&s->co);
    
    printf("%d\n", s->temp);  // ✓ 仍然是 10
    
    co_end(&s->co);
}
```

## 🚀 性能分析

### 协程切换开销

```c
// 协程切换就是这样：
state = __LINE__;  // 写一个 int
return;            // 返回

// 对比线程切换：
// 1. 保存所有寄存器
// 2. 切换页表
// 3. 恢复寄存器
// 4. 跳转执行
```

协程切换 **~10 纳秒**，线程切换 **~1-10 微秒**，快 **100-1000 倍**！

## 🎓 总结

### 核心技术

1. **Duff's Device** - 让 case 标签可以出现在任何地方
2. **`__LINE__` 宏** - 自动生成唯一的状态值
3. **状态保存** - 用一个 int 记录执行位置
4. **轮询调度** - 依次执行所有任务，遇到 yield 就切换

### 关键优势

- ✅ 单线程，满足题目要求
- ✅ 无栈，内存开销极小
- ✅ 纯 C，高度可移植
- ✅ 代码清晰，易于维护
- ✅ 通用框架，易于扩展

### 局限性

- ❌ 局部变量会丢失（需用状态结构）
- ❌ 不能使用 switch 语句（被宏占用）
- ❌ 只能在函数内部 yield（不能跨函数）

### 适用场景

- ✅ 嵌入式系统
- ✅ 事件驱动程序
- ✅ 状态机实现
- ✅ 协议处理
- ✅ 任何需要轻量级并发的场景

---

**这就是无栈协程的魔法！🎩✨**
