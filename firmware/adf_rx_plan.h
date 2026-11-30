#pragma once
#include <stdint.h>
// Offline hybrid DVMEGA R=1 PLL and upstream mode profiles.
// No GPIO access here; not a validated physical configuration.
constexpr uint8_t RX_PLAN_WORDS=14;
bool adfRxPlan(uint8_t mode,uint32_t hz,bool lowYSF,uint32_t (&out)[RX_PLAN_WORDS]);

bool adfRxPlanMatches(uint8_t mode,uint32_t hz,bool lowYSF,const uint32_t (&expected)[RX_PLAN_WORDS]);
