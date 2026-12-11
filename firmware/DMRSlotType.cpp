#include "Arduino.h"
/*
 *   Copyright (C) 2015 by Jonathan Naylor G4KLX
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include "Globals.h"
#include "DMRSlotType.h"
#include "Utils.h"

const uint16_t ENCODING_TABLE_2087[] PROGMEM =
	{0x0000U, 0xB08EU, 0xE093U, 0x501DU, 0x70A9U, 0xC027U, 0x903AU, 0x20B4U, 0x60DCU, 0xD052U, 0x804FU, 0x30C1U,
	 0x1075U, 0xA0FBU, 0xF0E6U, 0x4068U, 0x7036U, 0xC0B8U, 0x90A5U, 0x202BU, 0x009FU, 0xB011U, 0xE00CU, 0x5082U,
	 0x10EAU, 0xA064U, 0xF079U, 0x40F7U, 0x6043U, 0xD0CDU, 0x80D0U, 0x305EU, 0xD06CU, 0x60E2U, 0x30FFU, 0x8071U,
	 0xA0C5U, 0x104BU, 0x4056U, 0xF0D8U, 0xB0B0U, 0x003EU, 0x5023U, 0xE0ADU, 0xC019U, 0x7097U, 0x208AU, 0x9004U,
	 0xA05AU, 0x10D4U, 0x40C9U, 0xF047U, 0xD0F3U, 0x607DU, 0x3060U, 0x80EEU, 0xC086U, 0x7008U, 0x2015U, 0x909BU,
	 0xB02FU, 0x00A1U, 0x50BCU, 0xE032U, 0x90D9U, 0x2057U, 0x704AU, 0xC0C4U, 0xE070U, 0x50FEU, 0x00E3U, 0xB06DU,
	 0xF005U, 0x408BU, 0x1096U, 0xA018U, 0x80ACU, 0x3022U, 0x603FU, 0xD0B1U, 0xE0EFU, 0x5061U, 0x007CU, 0xB0F2U,
	 0x9046U, 0x20C8U, 0x70D5U, 0xC05BU, 0x8033U, 0x30BDU, 0x60A0U, 0xD02EU, 0xF09AU, 0x4014U, 0x1009U, 0xA087U,
	 0x40B5U, 0xF03BU, 0xA026U, 0x10A8U, 0x301CU, 0x8092U, 0xD08FU, 0x6001U, 0x2069U, 0x90E7U, 0xC0FAU, 0x7074U,
	 0x50C0U, 0xE04EU, 0xB053U, 0x00DDU, 0x3083U, 0x800DU, 0xD010U, 0x609EU, 0x402AU, 0xF0A4U, 0xA0B9U, 0x1037U,
	 0x505FU, 0xE0D1U, 0xB0CCU, 0x0042U, 0x20F6U, 0x9078U, 0xC065U, 0x70EBU, 0xA03DU, 0x10B3U, 0x40AEU, 0xF020U,
	 0xD094U, 0x601AU, 0x3007U, 0x8089U, 0xC0E1U, 0x706FU, 0x2072U, 0x90FCU, 0xB048U, 0x00C6U, 0x50DBU, 0xE055U,
	 0xD00BU, 0x6085U, 0x3098U, 0x8016U, 0xA0A2U, 0x102CU, 0x4031U, 0xF0BFU, 0xB0D7U, 0x0059U, 0x5044U, 0xE0CAU,
	 0xC07EU, 0x70F0U, 0x20EDU, 0x9063U, 0x7051U, 0xC0DFU, 0x90C2U, 0x204CU, 0x00F8U, 0xB076U, 0xE06BU, 0x50E5U,
	 0x108DU, 0xA003U, 0xF01EU, 0x4090U, 0x6024U, 0xD0AAU, 0x80B7U, 0x3039U, 0x0067U, 0xB0E9U, 0xE0F4U, 0x507AU,
	 0x70CEU, 0xC040U, 0x905DU, 0x20D3U, 0x60BBU, 0xD035U, 0x8028U, 0x30A6U, 0x1012U, 0xA09CU, 0xF081U, 0x400FU,
	 0x30E4U, 0x806AU, 0xD077U, 0x60F9U, 0x404DU, 0xF0C3U, 0xA0DEU, 0x1050U, 0x5038U, 0xE0B6U, 0xB0ABU, 0x0025U,
	 0x2091U, 0x901FU, 0xC002U, 0x708CU, 0x40D2U, 0xF05CU, 0xA041U, 0x10CFU, 0x307BU, 0x80F5U, 0xD0E8U, 0x6066U,
	 0x200EU, 0x9080U, 0xC09DU, 0x7013U, 0x50A7U, 0xE029U, 0xB034U, 0x00BAU, 0xE088U, 0x5006U, 0x001BU, 0xB095U,
	 0x9021U, 0x20AFU, 0x70B2U, 0xC03CU, 0x8054U, 0x30DAU, 0x60C7U, 0xD049U, 0xF0FDU, 0x4073U, 0x106EU, 0xA0E0U,
	 0x90BEU, 0x2030U, 0x702DU, 0xC0A3U, 0xE017U, 0x5099U, 0x0084U, 0xB00AU, 0xF062U, 0x40ECU, 0x10F1U, 0xA07FU,
	 0x80CBU, 0x3045U, 0x6058U, 0xD0D6U};

// The codeword of each data bit: the code is linear, so a codeword is the
// XOR of the columns of its set data bits.
static const uint32_t COLUMNS_1987[8] PROGMEM = {0x00C75UL, 0x0149FUL, 0x0254BUL, 0x046E3UL, 0x081B3UL, 0x10366UL, 0x206CCUL, 0x401EDUL};

CDMRSlotType::CDMRSlotType()
{
}

// Nearest of the 256 codewords, walked in Gray-code order (one column per
// step). Between equally near codewords it keeps the error pattern whose
// lowest differing bit is set, and it corrects nothing when the nearest is
// six bits away. That gives MMDVM's 2,048-entry syndrome table's answer for
// every one of the 2^19 received words (test/slot_type_test.cpp), without
// the table's 5 KB of flash.
uint8_t CDMRSlotType::decode2087(const uint8_t* data) const
{
  uint32_t code = (uint32_t(data[0U]) << 11) + (data[1U] << 3) + (data[2U] >> 5);

  uint32_t codeword = 0U, bestError = code;
  uint8_t  value = 0U, best = 0U, bestWeight = countBits32(code);
  for (uint8_t i = 1U; i != 0U; i++) {
    uint8_t bit = 0U;
    while (!(i & (1U << bit)))
      bit++;
    codeword ^= pgm_read_dword(&COLUMNS_1987[bit]);
    value ^= 1U << bit;

    uint32_t error = code ^ codeword;
    uint8_t weight = countBits32(error);
    uint32_t diff = error ^ bestError;
    if (weight < bestWeight || (weight == bestWeight && (error & diff & (0U - diff)))) {
      bestWeight = weight;
      bestError  = error;
      best       = value;
    }
  }

  return bestWeight >= 6U ? uint8_t(code >> 11) : best;
}

void CDMRSlotType::decode(const uint8_t* frame, uint8_t& colorCode, uint8_t& dataType) const
{
  uint8_t slotType[3U];
  slotType[0U]  = (frame[12U] << 2) & 0xFCU;
  slotType[0U] |= (frame[13U] >> 6) & 0x03U;

  slotType[1U]  = (frame[13U] << 2) & 0xC0U;
  slotType[1U] |= (frame[19U] << 2) & 0x3CU;
  slotType[1U] |= (frame[20U] >> 6) & 0x03U;

  slotType[2U]  = (frame[20U] << 2) & 0xF0U;

  uint8_t code = decode2087(slotType);

  colorCode = (code >> 4) & 0x0FU;
  dataType  = (code >> 0) & 0x0FU;
}

void CDMRSlotType::encode(uint8_t colorCode, uint8_t dataType, uint8_t* frame) const
{
  uint8_t slotType[3U];
  slotType[0U]  = (colorCode << 4) & 0xF0U;
  slotType[0U] |= (dataType  << 0) & 0x0FU;

  uint16_t cksum = pgm_read_word(&ENCODING_TABLE_2087[slotType[0U]]);

  slotType[1U] = (cksum >> 0) & 0xFFU;
  slotType[2U] = (cksum >> 8) & 0xFFU;

  frame[12U] = (frame[12U] & 0xC0U) | ((slotType[0U] >> 2) & 0x3FU);
  frame[13U] = (frame[13U] & 0x0FU) | ((slotType[0U] << 6) & 0xC0U) | ((slotType[1U] >> 2) & 0x30U);
  frame[19U] = (frame[19U] & 0xF0U) | ((slotType[1U] >> 2) & 0x0FU);
  frame[20U] = (frame[20U] & 0x03U) | ((slotType[1U] << 6) & 0xC0U) | ((slotType[2U] >> 2) & 0x3CU);
}

