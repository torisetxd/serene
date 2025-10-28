#pragma once
#include <stdint.h>

// The only point of this function is to remap and mask the pic chip 
// so it shuts the fuck up
void pic_remap_and_disable(uint8_t offset1, uint8_t offset2);