// Copyright (C) 2026 MW0MWZ
// SPDX-License-Identifier: GPL-2.0-or-later
// The band edges: 144-148 and 430-450 MHz, or 144-146 and 430-440 MHz in
// the Japan build.
#include "adf_rx_plan.h"
#include "rf_profile.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
#ifdef DVMEGA_JAPAN
 assert(VHF_MAX_HZ==146000000UL&&UHF_MAX_HZ==440000000UL);
#else
 assert(VHF_MAX_HZ==148000000UL&&UHF_MAX_HZ==450000000UL);
#endif
 assert(VHF_MIN_HZ==144000000UL&&UHF_MIN_HZ==430000000UL);
 assert(isVHF(VHF_MAX_HZ)&&isVHF(199999999UL)&&!isVHF(200000000UL)&&!isVHF(UHF_MIN_HZ));
 uint32_t w;uint32_t plan[RX_PLAN_WORDS];
 for(bool rx:{false,true})for(uint32_t lo:{VHF_MIN_HZ,UHF_MIN_HZ}){
  uint32_t hi=lo==VHF_MIN_HZ?VHF_MAX_HZ:UHF_MAX_HZ;
  assert(adfReg0(lo,rx,w)&&adfReg0(hi,rx,w)&&adfReg0((lo+hi)/2,rx,w));
  assert(!adfReg0(lo-1,rx,w)&&!adfReg0(hi+1,rx,w));
  for(uint8_t m:{1,2,3,4,5,6,7})assert(adfRxPlan(m,lo,false,plan)&&adfRxPlan(m,hi,false,plan)&&!adfRxPlan(m,lo-1,false,plan)&&!adfRxPlan(m,hi+1,false,plan));
 }
 assert(!adfReg0(420000000UL,false,w)&&!adfReg0(200000000UL,false,w)&&!adfReg0(222000000UL,false,w));
#ifdef DVMEGA_JAPAN
 assert(!adfReg0(147000000UL,false,w)&&!adfReg0(445000000UL,false,w));
#endif
 printf("band edges %u-%u and %u-%u Hz PASS\n",unsigned(VHF_MIN_HZ),unsigned(VHF_MAX_HZ),unsigned(UHF_MIN_HZ),unsigned(UHF_MAX_HZ));
}
