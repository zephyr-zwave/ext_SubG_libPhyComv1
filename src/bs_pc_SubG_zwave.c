/*
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Z-Wave (ITU-T G.9959) and Z-Wave Long Range (5009) frame formats and timing on the sub-GHz phy.
 */
#include <string.h>
#include "bs_pc_SubG_zwave.h"
#include "bs_pc_SubG_utils.h"

/** Bits in a byte. */
#define BITS 8
/** Length of the start of frame delimiter (G.9959 Table 7-11). */
#define SOF_BITS 8

/** Preamble a receiver needs to synchronize once it is on the channel; a model choice. */
#define MIN_PREAMBLE_BITS 16

/** Initial value of the 8 bit checksum of R1 and R2 (G.9959 clause 8.1.3.8). */
#define LRC_SEED 0xFF
/** CRC-CCITT polynomial of R3 (G.9959 clause 8.1.3.9) and LR1. */
#define CRC_POLY 0x1021
/** CRC-CCITT initial value of R3 (G.9959 clause 8.1.3.9) and LR1. */
#define CRC_SEED 0x1D0F
/** Most significant bit of the CRC. */
#define CRC_MSB 0x8000

const uint32_t pSubG_zw_bit_rate[PSUBG_ZW_N_RATES] = {9600, 40000, 100000, 100000};
const uint16_t pSubG_zw_preamble_bytes[PSUBG_ZW_N_RATES] = {10, 10, 40, 40};
const uint16_t pSubG_zw_beam_preamble_bytes[PSUBG_ZW_N_RATES] = {0, 20, 8, 8};

/** Modulation of each rate. */
static const pSubG_modulation_t modulation[PSUBG_ZW_N_RATES] = {
  PSUBG_MOD_ZWAVE_R1, PSUBG_MOD_ZWAVE_R2, PSUBG_MOD_ZWAVE_R3, PSUBG_MOD_ZWAVE_LR1,
};

/** Start of frame delimiter of each rate. */
static const pSubG_address_t sof[PSUBG_ZW_N_RATES] = {
  PSUBG_ZW_SOF, PSUBG_ZW_SOF, PSUBG_ZW_SOF, PSUBG_ZW_SOF_LR,
};

/**
 * Bits a receiver which hops needs to tell if there is a preamble; a model choice. All of them
 * together must be shorter than any preamble minus MIN_PREAMBLE_BITS.
 */
static const uint16_t dwell_bits[PSUBG_ZW_N_RATES] = {4, 8, 8, 8};

uint32_t pSubG_zw_bits_to_us(pSubG_zw_rate_t rate, uint32_t bits) {
  uint32_t bps = pSubG_zw_bit_rate[rate];

  return ((uint64_t)bits * 1000000 + bps - 1) / bps;
}

void pSubG_zw_fill_tx(pSubG_tx_t *tx, bs_time_t start, pSubG_zw_rate_t rate, pSubG_freq_t freq,
                      double power_dBm, uint32_t preamble_bits, uint16_t psdu_size) {
  uint32_t bits = preamble_bits + SOF_BITS + psdu_size * BITS;

  memset(tx, 0, sizeof(*tx));
  tx->start_time = start;
  /* Without the end of frame delimiter of R1 in G.9959: chips do not send it, see 5004 */
  tx->end_time = start + pSubG_zw_bits_to_us(rate, bits);
  tx->abort.abort_time = TIME_NEVER;
  tx->abort.recheck_time = TIME_NEVER;
  tx->phy_address = sof[rate];
  tx->radio_params.modulation = modulation[rate];
  tx->radio_params.center_freq = freq;
  tx->power_level = pSubG_power_from_d(power_dBm);
  tx->bit_rate = pSubG_zw_bit_rate[rate];
  tx->preamble_duration = pSubG_zw_bits_to_us(rate, preamble_bits);
  tx->sync_duration = pSubG_zw_bits_to_us(rate, SOF_BITS);
  tx->packet_duration = pSubG_zw_bits_to_us(rate, bits);
  tx->packet_size = psdu_size;
}

void pSubG_zw_fill_rx_channel(pSubG_rx_channel_t *ch, pSubG_zw_rate_t rate, pSubG_freq_t freq) {
  ch->radio_params.modulation = modulation[rate];
  ch->radio_params.center_freq = freq;
  ch->phy_address = sof[rate];
  ch->dwell_time = pSubG_zw_bits_to_us(rate, dwell_bits[rate]);
  ch->min_preamble = pSubG_zw_bits_to_us(rate, MIN_PREAMBLE_BITS);
}

uint32_t pSubG_zw_beam_check_us(pSubG_zw_rate_t rate) {
  /* Worst case: it starts when there is just too little preamble left to synchronize */
  return pSubG_zw_bits_to_us(rate, MIN_PREAMBLE_BITS + SOF_BITS
                                     + pSubG_zw_beam_size(rate) * BITS + 1);
}

/** @brief 8 bit checksum of R1 and R2. */
static uint8_t lrc(const uint8_t *data, uint16_t size) {
  uint8_t sum = LRC_SEED;

  while (size--) {
    sum ^= *data++;
  }
  return sum;
}

/** @brief CRC-CCITT of R3 and LR1. */
static uint16_t crc(const uint8_t *data, uint16_t size) {
  uint16_t sum = CRC_SEED;

  while (size--) {
    sum ^= *data++ << BITS;
    for (int i = 0; i < BITS; i++) {
      sum = (sum & CRC_MSB) ? (sum << 1) ^ CRC_POLY : sum << 1;
    }
  }
  return sum;
}

uint16_t pSubG_zw_add_fcs(pSubG_zw_rate_t rate, uint8_t *psdu, uint16_t size) {
  if (rate >= PSUBG_ZW_R3) {
    uint16_t sum = crc(psdu, size);

    psdu[size++] = sum >> BITS;
    psdu[size++] = sum & UINT8_MAX;
  } else {
    psdu[size] = lrc(psdu, size);
    size++;
  }
  return size;
}

int pSubG_zw_check_fcs(pSubG_zw_rate_t rate, const uint8_t *psdu, uint16_t size) {
  uint16_t fcs_size = (rate >= PSUBG_ZW_R3) ? 2 : 1;

  if (size <= fcs_size) {
    return -1;
  }
  size -= fcs_size;
  if (rate >= PSUBG_ZW_R3) {
    uint16_t sum = crc(psdu, size);

    return ((psdu[size] == sum >> BITS) && (psdu[size + 1] == (sum & UINT8_MAX))) ? size : -1;
  }
  return (psdu[size] == lrc(psdu, size)) ? size : -1;
}
