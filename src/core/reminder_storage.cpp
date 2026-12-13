#include "reminder_storage.h"
#include "reminder.h"
#include "audio/songs.h"
#include "pico/flash.h"
#include "hardware/flash.h"
#include <cstring>
#include <cstdio>


struct StorageData {
    uint32_t magic_number = 0xABCD1234;
    uint32_t version; 
    uint32_t reminder_count;
    Reminder reminders[ReminderQueue::MAX];
    uint32_t song;          // NEW in version 2: alarm song index (see audio/songs.h)
};

// Version 1 had no song field. Its layout is a prefix of version 2, so v1
// data still loads (the song just stays at its default).
constexpr uint32_t STORAGE_VERSION = 2;

struct FlashWriteParams {
    const uint8_t* buffer;
};

static_assert(sizeof(StorageData) <= FLASH_SECTOR_SIZE);

// The last 4 KB sector of flash. PICO_FLASH_SIZE_BYTES comes from the board
// header (4 MB on the Pico 2 W), so this is 0x3FF000.
static constexpr uint32_t STORAGE_OFFSET = PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE;

// Linker symbol: the first address after our program in flash.
extern "C" char __flash_binary_end;

// true if the program image would overlap the storage sector (erasing it would
// then wipe our own code). Today the program is ~350 KB, so this is far off.
static bool storageOverlapsProgram() {
    return (uintptr_t)&__flash_binary_end > XIP_BASE + STORAGE_OFFSET;
}

// stores function in RAM instead of flash becuase flash temporarily can't be accessed when being read or written
void __not_in_flash_func(writeFlash)(void* param) {
    FlashWriteParams* params = (FlashWriteParams*)param;
    flash_range_erase(STORAGE_OFFSET, FLASH_SECTOR_SIZE);
    flash_range_program(STORAGE_OFFSET, params->buffer, FLASH_SECTOR_SIZE);
}

bool saveReminders(const ReminderQueue& queue, int song) {
    if (storageOverlapsProgram()) {
        printf("Flash save refused: program overlaps storage sector\n");
        return false;
    }

    static StorageData storage;                    // CHANGED: static, off the stack
    alignas(256) static uint8_t buffer[4096];      // CHANGED: static, off the stack

    storage = StorageData{};                       // NEW: reset (static keeps old values otherwise)
    storage.reminder_count = queue.size();
    for (int i = 0; i < queue.size(); i++) {
        storage.reminders[i] = queue.at(i);
    }
    storage.version = STORAGE_VERSION;
    storage.song = (uint32_t)song;

    memset(buffer, 0xFF, sizeof(buffer));
    memcpy(buffer, &storage, sizeof(storage));

    FlashWriteParams params;
    params.buffer = buffer;
    int result = flash_safe_execute(writeFlash, &params, 1000);
    if (result != PICO_OK) printf("Flash save failed: %d\n", result);   // NEW: so failures show up
    return result == PICO_OK;
}

bool loadReminders(ReminderQueue& queue, int& song) {
    // XIP_BASE (0x10000000) is where flash is mapped for reading -> 0x103FF000
    const StorageData* saved = (const StorageData*)(XIP_BASE + STORAGE_OFFSET);
    if(saved->magic_number != 0xABCD1234) {
        return false;
    }
    if(saved->version != 1 && saved->version != 2) {
        return false;
    }
    if(saved->reminder_count > ReminderQueue::MAX) {
        return false;
    }

    if(saved->version >= 2 && saved->song < (uint32_t)SONG_COUNT) {
        song = (int)saved->song;
    }
    return queue.restore(saved->reminders, saved->reminder_count);
}