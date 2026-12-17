#include "shared.h"

mutex_t modelLock;
queue_t cmdQueue;
std::atomic<bool> ledOn{false};

// 8 commands is plenty: core 0 drains the queue every loop pass (a few ms).
static constexpr uint CMD_QUEUE_LEN = 8;

void sharedInit() {
    mutex_init(&modelLock);
    // queue_t is a ring buffer in RAM guarded by a hardware spinlock, so both
    // cores can add/remove at the same time. (We don't use the raw inter-core
    // FIFO: the SDK's flash lockout already uses it.)
    queue_init(&cmdQueue, sizeof(Cmd), CMD_QUEUE_LEN);
}
