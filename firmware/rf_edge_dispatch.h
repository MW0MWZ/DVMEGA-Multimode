#pragma once
#include "rf_edge.h"
// Shared event dispatcher: caller handles fault recovery and receive sampling.
// Pins::rxDelay checks the candidate timing budget, not a measured external-edge deadline.
template<class Pins,class Hardware>
bool dispatchRfTransition(Hardware& hw,uint8_t ev,bool bit,bool four,bool invertTX=false){
 if(ev&RfEdge::FAULT)return false;
 if(ev&RfEdge::TX_BIT)Pins::tx(bit^invertTX);
 if(ev&RfEdge::TX_LATCH){if(four&&!Pins::txDeadline())return false;if(!hw.commitTX())return false;}
 if(ev&RfEdge::RX_LATCH){Pins::tx(invertTX);if(four&&!Pins::rxDelay())return false;if(!hw.commitRX())return false;}
 return true;
}
