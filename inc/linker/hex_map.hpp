#ifndef HEX_MAP_HPP
#define HEX_MAP_HPP

#include <cstdint>

class HexMap{
public:
  uint32_t start_address;
  uint8_t byte[8];
  uint8_t byte_count;

  HexMap() {
    start_address = 0;
    byte_count = 0;
    for (int i = 0; i < 8; ++i) {
      byte[i] = 0;
    }
  }
};

#endif