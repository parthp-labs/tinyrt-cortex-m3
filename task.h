#include <stdint.h>

enum FunctionState
{
    READY,
    RUNNING,
    BLOCKED
};

struct Task
{
    uint32_t id;
    void (*task_func)(void *);
    enum FunctionState state;
    void *arg;
};