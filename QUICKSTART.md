# 快速开始指南

## 📦 文件说明

### 核心文件
- **`coroutine.h`** - 协程宏定义（核心实现，约50行）
- **`simple.c`** - 简化版示例（仅 task1 和 task2）
- **`main.c`** - 完整版示例（task1, task2, task3 + 通用调度器）

### 辅助文件
- **`Makefile`** - 构建脚本
- **`test.sh`** - 自动化测试脚本
- **`README.md`** - 详细文档

## 🚀 快速运行

### 选项 1: 运行简化版（推荐快速体验）

```bash
# 编译
gcc -o simple simple.c

# 准备测试文件
touch /tmp/a.txt /tmp/b.txt
> /tmp/a.txt
> /tmp/b.txt

# 运行（会一直运行直到任务完成）
./simple
```

然后在**另一个终端**执行：
```bash
# 触发 task1 打印 "hello-a"
echo "x" > /tmp/a.txt

# 等几秒，再触发打印 "hello-b"
echo "x" > /tmp/b.txt
```

### 选项 2: 运行完整版（演示扩展性）

```bash
# 使用 Makefile 编译并运行
make run
```

或手动：
```bash
gcc -o main main.c
touch /tmp/a.txt /tmp/b.txt
> /tmp/a.txt
> /tmp/b.txt
./main
```

### 选项 3: 自动化测试

```bash
chmod +x test.sh
./test.sh
```

## 📋 预期输出

### 简化版 (simple.c)

```
========== 开始运行 2 个任务 ==========
[Task1] 开始运行，等待 /tmp/a.txt 变为非空...
[Task2] 开始运行，将在 5 秒后打印...

# ... 当你执行 echo "x" > /tmp/a.txt 时 ...
hello-a
[Task1] 等待 /tmp/b.txt 变为非空...

# ... task2 延迟到达时 ...
hello
[Task2] 任务完成

# ... 当你执行 echo "x" > /tmp/b.txt 时 ...
hello-b
[Task1] 任务完成
========== 所有任务已完成 ==========
```

### 完整版 (main.c)

包含额外的 task3，每 500ms 打印一次计数：
```
========== 调度器启动，共 3 个任务 ==========
[Task1] 开始运行，等待 /tmp/a.txt 变为非空...
[Task2] 开始运行，将在 4 秒后打印...
[Task3] 计数任务开始，每隔 500ms 打印一次，共 10 次
[Task3] Count: 1
[Task3] Count: 2
hello-a
[Task1] 等待 /tmp/b.txt 变为非空...
[Task3] Count: 3
[Task3] Count: 4
hello
[Task2] 任务完成
[Task3] Count: 5
...
```

## 💡 如何添加新任务

### 第 1 步: 定义任务状态结构

```c
typedef struct {
    coroutine_t co;        // 必须包含
    // 你的状态变量
    int my_counter;
    long long timestamp;
} my_task_state_t;
```

### 第 2 步: 实现任务函数

```c
void my_task_run(my_task_state_t *state) {
    co_begin(&state->co);
    
    // 初始化
    state->my_counter = 0;
    printf("任务开始\n");
    
    // 等待某个条件
    co_wait(&state->co, some_condition_is_true());
    
    // 继续执行
    printf("条件满足，继续\n");
    state->my_counter++;
    
    // 主动让出控制权
    co_yield(&state->co);
    
    printf("任务结束\n");
    
    co_end(&state->co);
}
```

### 第 3 步: 在 main 中注册

**简化版风格**（直接轮询）:
```c
int main(void) {
    my_task_state_t my_task = {0};
    co_init(&my_task.co);
    
    while (!co_is_finished(&my_task.co)) {
        my_task_run(&my_task);
        usleep(10000);
    }
    
    return 0;
}
```

**完整版风格**（使用调度器）:
```c
int main(void) {
    scheduler_t scheduler = {0};
    
    my_task_state_t my_task = {0};
    co_init(&my_task.co);
    scheduler_add_task(&scheduler, (task_func_t)my_task_run, 
                       &my_task, &my_task.co);
    
    scheduler_run(&scheduler);
    return 0;
}
```

## ⚠️ 重要注意事项

### 1. 局部变量问题

❌ **错误**: 在协程中使用普通局部变量
```c
void task_run(task_state_t *state) {
    co_begin(&state->co);
    
    int temp = 10;  // 错误！
    co_yield(&state->co);
    printf("%d\n", temp);  // temp 的值已丢失
    
    co_end(&state->co);
}
```

✅ **正确**: 使用状态结构存储数据
```c
typedef struct {
    coroutine_t co;
    int temp;  // 作为状态的一部分
} task_state_t;

void task_run(task_state_t *state) {
    co_begin(&state->co);
    
    state->temp = 10;  // 正确！
    co_yield(&state->co);
    printf("%d\n", state->temp);  // OK
    
    co_end(&state->co);
}
```

### 2. 不能使用 switch

协程内部不能再使用 `switch` 语句（因为宏已经用了）：

❌ **错误**:
```c
void task_run(task_state_t *state) {
    co_begin(&state->co);
    
    switch(state->value) {  // 编译错误！
        case 1: ...
    }
    
    co_end(&state->co);
}
```

✅ **替代方案**:
```c
// 使用 if-else
if (state->value == 1) {
    ...
} else if (state->value == 2) {
    ...
}

// 或者提取到辅助函数
void handle_value(int value) {
    switch(value) {  // OK，不在协程内部
        case 1: ...
    }
}

void task_run(task_state_t *state) {
    co_begin(&state->co);
    handle_value(state->value);
    co_end(&state->co);
}
```

### 3. 调度器会轮询

所有任务会在一个循环中轮流执行，每次执行到 `co_yield` 或 `co_wait` 就会返回。

建议在循环中加入 `usleep()`，避免 CPU 占用过高。

## 🔧 常见问题

### Q: 为什么不能用 sleep()?

A: `sleep()` 会阻塞整个线程，导致其他协程也无法运行。必须用非阻塞的方式实现延迟，即通过 `co_wait()` 等待时间条件。

### Q: 最多能创建多少个任务？

A: 完整版默认 `MAX_TASKS = 16`，可以修改。简化版没有限制，手动添加即可。

### Q: 能在协程中调用其他函数吗？

A: 可以，但那个函数内部不能使用 `co_yield/co_wait`。如果需要，应该将那个函数也改写为协程并用 "spawn" 的方式调用（类似 protothreads 的做法）。

### Q: 性能如何？

A: 协程切换开销极小（只是更新一个 int 变量），远低于线程切换。内存占用也极低（每个协程仅 8 字节）。

### Q: 能移植到其他平台吗？

A: 是的！代码是纯 C99 标准（除了 `clock_gettime` 需要 POSIX），可以轻松移植到嵌入式系统、Windows 等。

## 📚 进阶阅读

- 查看 `README.md` 了解详细原理
- 阅读 `coroutine.h` 理解宏的实现（仅50行）
- 参考 Simon Tatham 和 Adam Dunkels 的原始论文

## 🎯 核心优势总结

✅ **单线程** - 满足题目要求  
✅ **无栈** - 每个协程仅 8 字节  
✅ **纯 C** - 标准 C99，无汇编  
✅ **可移植** - 跨平台兼容  
✅ **易扩展** - 添加新任务只需几行代码  
✅ **代码清晰** - 比状态机易读  

---

**Enjoy Coding! 🚀**
