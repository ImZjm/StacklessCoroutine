# C 语言无栈协程实现

## 📋 题目要求

在 Linux 下，只能用**单线程**，不准用多线程、多进程，用 **C 语言**实现一个例子：
- 执行 2 个耗时较长的任务
- 不准用 `setjmp/longjmp`
- 不准用任何栈切换
- 代码需要**通用化**，方便扩展更多任务

## 🎯 解决方案

本实现基于 **Duff's Device** 和 **`__LINE__` 宏**技巧，实现了类似 C++20/Python 的**无栈协程**（Stackless Coroutine）。

核心思想来自：
- **Simon Tatham** 的 [Coroutines in C](https://www.chiark.greenend.org.uk/~sgtatham/coroutines.html)
- **Adam Dunkels** 的 [Protothreads](https://dunkels.com/adam/pt/)

## 🔧 核心原理

### 1. Duff's Device 技巧

利用 C 语言的一个特性：`switch` 语句的 `case` 标签可以出现在嵌套的代码块中。

```c
switch (state) {
    case 0:
        printf("开始\n");
        state = 1;
        return;
    case 1:
        printf("继续\n");
}
```

### 2. `__LINE__` 宏自动生成唯一状态

使用 `__LINE__` 宏可以自动为每个让出点生成唯一的状态值：

```c
#define co_yield(co) \
    do { \
        (co)->state = __LINE__; \
        return; \
        case __LINE__:; \
    } while(0)
```

每次调用 `co_yield()` 时：
1. 保存当前行号到 `state`
2. 返回到调度器
3. 下次进入时跳转到对应的 `case __LINE__:` 继续执行

### 3. 协程宏定义

```c
co_begin(co)           // 协程开始（展开为 switch 语句）
co_end(co)             // 协程结束
co_yield(co)           // 让出控制权，下次继续
co_wait(co, condition) // 等待条件满足
```

## 📁 文件结构

```
.
├── coroutine.h     # 协程宏定义（核心实现）
├── main.c          # 主程序（包含 task1, task2, task3 和调度器）
├── Makefile        # 构建文件
├── test.sh         # 自动化测试脚本
└── README.md       # 本文档
```

## 🚀 编译和运行

### 方法 1: 使用 Makefile

```bash
# 编译
make

# 准备测试文件并运行
make run
```

### 方法 2: 手动编译

```bash
# 编译
gcc -Wall -Wextra -std=c99 -O2 -o main main.c

# 准备测试环境
touch /tmp/a.txt /tmp/b.txt
> /tmp/a.txt  # 清空为 0 字节
> /tmp/b.txt  # 清空为 0 字节

# 运行
./main
```

### 方法 3: 自动化测试

```bash
# 给测试脚本执行权限
chmod +x test.sh

# 运行自动化测试
./test.sh
```

## 🧪 测试方法

程序运行后，在**另一个终端**执行以下命令来触发任务：

```bash
# 触发 task1 打印 "hello-a"
echo "x" > /tmp/a.txt

# 触发 task1 打印 "hello-b"
echo "x" > /tmp/b.txt
```

同时，task2 会在随机延迟（3-7秒）后自动打印 `hello`。
task3 会每隔 500ms 打印计数，演示协程的通用性。

## 📊 运行效果示例

```
========== 调度器启动，共 3 个任务 ==========
[Task1] 开始运行，等待 /tmp/a.txt 变为非空...
[Task2] 开始运行，将在 5 秒后打印...
[Task3] 计数任务开始，每隔 500ms 打印一次，共 10 次
[Task3] Count: 1
[Task3] Count: 2
[Task3] Count: 3
hello-a                          # 当 a.txt 被写入时
[Task1] 等待 /tmp/b.txt 变为非空...
[Task3] Count: 4
[Task3] Count: 5
hello                            # task2 延迟到达
[Task2] 任务完成
[Task3] Count: 6
hello-b                          # 当 b.txt 被写入时
[Task1] 任务完成
[Task3] Count: 7
[Task3] Count: 8
[Task3] Count: 9
[Task3] Count: 10
[Task3] 任务完成
========== 所有任务已完成 ==========
```

## ✨ 核心特性

### ✅ 满足所有要求

- ✅ 单线程实现
- ✅ 不使用多线程/多进程
- ✅ 纯 C 语言（C99 标准）
- ✅ 不使用 `setjmp/longjmp`
- ✅ 不使用栈切换
- ✅ 高度通用化，易于扩展

### 💡 技术亮点

1. **零额外栈开销**：每个协程只需 8 字节（一个 `coroutine_t` 结构）
2. **高度可移植**：纯 C99，不依赖平台特定代码
3. **易于扩展**：添加新任务只需定义状态结构和执行函数
4. **直观的代码流程**：避免了复杂的状态机写法

### 🎨 扩展性演示

添加新任务非常简单：

```c
// 1. 定义任务状态
typedef struct {
    coroutine_t co;
    int my_data;
} my_task_state_t;

// 2. 实现任务函数
void my_task_run(my_task_state_t *state) {
    co_begin(&state->co);
    
    // 你的逻辑...
    co_wait(&state->co, some_condition);
    printf("做点什么\n");
    
    co_end(&state->co);
}

// 3. 在 main 中注册
my_task_state_t my_task = {0};
co_init(&my_task.co);
scheduler_add_task(&scheduler, (task_func_t)my_task_run, 
                   &my_task, &my_task.co);
```

## 🔬 技术细节

### 局部变量限制

由于不保存栈，协程内的局部变量在 `co_yield`/`co_wait` 后会丢失。

❌ **错误示例**：
```c
void task_run(task_state_t *state) {
    co_begin(&state->co);
    
    int count = 0;  // 错误！yield 后会丢失
    co_yield(&state->co);
    printf("%d\n", count);  // 未定义行为
    
    co_end(&state->co);
}
```

✅ **正确示例**：
```c
typedef struct {
    coroutine_t co;
    int count;  // 作为状态的一部分
} task_state_t;

void task_run(task_state_t *state) {
    co_begin(&state->co);
    
    state->count = 0;
    co_yield(&state->co);
    printf("%d\n", state->count);  // 正确！
    
    co_end(&state->co);
}
```

### 不能嵌套 switch

协程函数内部不能再使用 `switch` 语句（因为协程宏本身使用了 `switch`）。

如果需要 switch，可以：
1. 将其提取到单独的辅助函数
2. 使用 if-else 替代

### 调度策略

当前使用简单的**轮询调度**（Round-Robin）：
- 每次循环依次执行所有未完成的任务
- 每个任务执行一次后让出控制权
- 使用 `usleep(10000)` 避免 CPU 100% 占用

## 📚 参考资料

1. [Simon Tatham - Coroutines in C](https://www.chiark.greenend.org.uk/~sgtatham/coroutines.html)
2. [Adam Dunkels - Protothreads](https://dunkels.com/adam/pt/)
3. [Tom Duff's Device](https://en.wikipedia.org/wiki/Duff%27s_device)
4. [Russ Cox - On Duff's Device and Coroutines](https://research.swtch.com/duff)

## 🎓 原理深入解析

### 宏展开示例

原始代码：
```c
void task_run(task_state_t *state) {
    co_begin(&state->co);
    printf("步骤1\n");
    co_yield(&state->co);
    printf("步骤2\n");
    co_end(&state->co);
}
```

宏展开后等价于：
```c
void task_run(task_state_t *state) {
    switch(state->co.state) { 
        case 0:
            printf("步骤1\n");
            do {
                state->co.state = 5;  // __LINE__ = 5
                return;
                case 5:;
            } while(0);
            printf("步骤2\n");
    }
    state->co.finished = 1;
    state->co.state = 0;
}
```

### 执行流程

第一次调用：
1. `state = 0`，进入 `case 0`
2. 打印"步骤1"
3. 保存 `state = 5`，返回

第二次调用：
1. `state = 5`，跳转到 `case 5`
2. 打印"步骤2"
3. 设置 `finished = 1`

## 🏆 优势对比

| 方案 | 内存开销 | 可移植性 | 复杂度 | 局限性 |
|------|---------|---------|--------|--------|
| 多线程 | 高（每线程需要栈） | 中等 | 低 | 题目不允许 |
| 状态机 | 低 | 高 | 高（难维护） | 代码不直观 |
| setjmp/longjmp | 中 | 中 | 中 | 题目不允许 |
| **本方案** | **极低（8字节）** | **高（纯C99）** | **低** | **局部变量限制** |

## 🤝 贡献

这是一个开放性题目的参考解答，欢迎提出改进建议！

## 📄 许可证

本代码为教育目的，可自由使用和修改。

---

**实现日期**: 2025年11月
**核心技术**: Duff's Device + `__LINE__` 宏
**灵感来源**: Simon Tatham & Adam Dunkels
