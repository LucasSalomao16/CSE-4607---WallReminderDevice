#include "reminder_storage.h"
#include "reminder.h"
#include "pico/flash.h"
#include "hardware/flash.h"
#include <cstring>

struct StorageData {
    uint32_t magic_number = 0xABCD1234;
    uint32_t version; 
    uint32_t reminder_count;
    Reminder reminders[ReminderQueue::MAX];
};

struct FlashWriteParams {
    const uint8_t* buffer;
};

static_assert(sizeof(StorageData) <= 4096);

// stores function in RAM instead of flash becuase flash temporarily can't be accessed when being read or written 
void __not_in_flash_func(writeFlash)(void* param) { 
    FlashWriteParams* params = (FlashWriteParams*)param;
    flash_range_erase(0x3FF000, 0x1000);
    flash_range_program(0x3FF000, params->buffer, 0x1000);
}

bool saveReminders(const ReminderQueue& queue) {
    StorageData storage; 
    storage.reminder_count = queue.size();
    for(int i = 0; i < queue.size(); i++) {
        storage.reminders[i] = queue.at(i);
    }

     
    alignas(256) uint8_t buffer[4096];
    memset(buffer, 0xFF, sizeof(buffer)); // fills buffer with 0xFF so nothing is unitialized
    storage.version = 1;
    memcpy(buffer, &storage, sizeof(storage)); // copies the reminders into beginning of buffer

    FlashWriteParams params;
    params.buffer = buffer;
    int result = flash_safe_execute(writeFlash, &params, 1000);
    return result == PICO_OK;
}

bool loadReminders(ReminderQueue& queue) {
    const StorageData* saved = (const StorageData*) 0x103FF000;
    if(saved->magic_number != 0xABCD1234) {
        return false;
    }
    if(saved->version != 1) {
        return false;
    }
    if(saved->reminder_count > ReminderQueue::MAX) {
        return false;
    }

    return queue.restore(saved->reminders, saved->reminder_count);
}