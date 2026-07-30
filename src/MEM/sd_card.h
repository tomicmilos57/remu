#ifndef SD_CARD_H
#define SD_CARD_H
#include "../MEM/mem.h"
#include <cstdint>

class SD_CARD : public Device{
  public:
    SD_CARD();
    ~SD_CARD();
    void simulate_sd_card();
    void update(uint64_t);

  private:
    uint64_t last_cycle = 0;
    bool busy = false;
    uint8_t *disk_memory;
    uint64_t disk_size = 0;
    uint32_t fetch_local_word(uint32_t address);
    void persist_block(uint32_t address);
};

#endif
