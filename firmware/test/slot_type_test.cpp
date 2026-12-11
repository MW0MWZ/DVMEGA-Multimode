// Copyright (C) 2026 MW0MWZ
// SPDX-License-Identifier: GPL-2.0-or-later
// The DMR slot-type decoder without the syndrome table gives the table's
// answer (MMDVM_HS, test/slot_type_reference.h) for every received word,
// and encode/decode round-trips. Native only.
#include <stdint.h>
#include "DMRSlotType.h"
#include "slot_type_reference.h"
#include <cassert>
#include <cstdio>
int main(){
 CDMRSlotType st;
 // Every 19-bit word the decoder reads, placed where decode() takes it.
 for(uint32_t code=0;code<(1UL<<19);code++){
  uint8_t s[3]={uint8_t(code>>11),uint8_t(code>>3),uint8_t(code<<5)};
  uint8_t f[34]={};
  f[12]=s[0]>>2;f[13]=uint8_t(s[0]<<6)|((s[1]>>2)&0x30);f[19]=(s[1]>>2)&0x0f;f[20]=uint8_t(s[1]<<6)|((s[2]>>2)&0x3c);
  uint8_t cc,dt;st.decode(f,cc,dt);
  uint8_t want=ref::decode2087(code);
  assert(cc==(want>>4)&&dt==(want&15));
 }
 // Clean codewords from encode() decode to what went in.
 for(unsigned cc=0;cc<16;cc++)for(unsigned dt=0;dt<16;dt++){uint8_t f[34]={};st.encode(cc,dt,f);uint8_t c,d;st.decode(f,c,d);assert(c==cc&&d==dt);}
 puts("DMR slot type: 2^19 received words match the syndrome table, 256 round trips PASS");
}
