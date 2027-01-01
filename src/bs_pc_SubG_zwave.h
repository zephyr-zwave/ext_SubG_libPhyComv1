/*
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Z-Wave (ITU-T G.9959) and Z-Wave Long Range (5009) frame formats and timing on the sub-GHz phy.
 *
 * What every Z-Wave device model must agree on with the others to be interoperable: how a frame
 * maps to a phy transmission, how a receiver looks for one, and the frame check sequence.
 */
#ifndef BS_PC_SUBG_ZWAVE_H
#define BS_PC_SUBG_ZWAVE_H

#include <stdbool.h>
#include "bs_pc_SubG_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Data rates (G.9959 Table 7-2, and that of Long Range). */
typedef enum {
  /** 9.6 kbit/s. */
  PSUBG_ZW_R1 = 0,
  /** 40 kbit/s. */
  PSUBG_ZW_R2,
  /** 100 kbit/s. */
  PSUBG_ZW_R3,
  /** 100 kbit/s of Long Range. */
  PSUBG_ZW_LR1,
  /** How many there are. */
  PSUBG_ZW_N_RATES,
} pSubG_zw_rate_t;

/** Start of frame delimiter, used as sync word (G.9959 Table 7-11). */
#define PSUBG_ZW_SOF 0xF0
/** The one of Long Range (5009 clause 5.3). */
#define PSUBG_ZW_SOF_LR 0x5E

/** Offset of the R1 center frequency from the channel's, in Hz (G.9959 Table 7-4). */
#define PSUBG_ZW_R1_FREQ_OFFSET 20000

/**
 * Biggest PSDU of all rates, in bytes, with FCS: that of LR1 (aPhyMaxFrameSizeLR1, 5009 Table
 * 5.27). That of R3 is 170 (G.9959 Table 7-27).
 */
#define PSUBG_ZW_MAX_PSDU 190

/** Most bytes of FCS (G.9959 clauses 8.1.3.8 and 8.1.3.9). */
#define PSUBG_ZW_MAX_FCS 2

/** @name Beam frames (G.9959 clause 8.1.3.10): tag, node ID and home ID hash, without FCS @{ */
/** Length, in bytes, of those with home ID hash. */
#define PSUBG_ZW_BEAM_SIZE 3
/** Length, in bytes, of those of Long Range, which also have the transmit power (5009). */
#define PSUBG_ZW_BEAM_SIZE_LR 4
/** Length, in bytes, of those without. */
#define PSUBG_ZW_BEAM_SIZE_NO_HASH 2
/** First byte. */
#define PSUBG_ZW_BEAM_TAG 0x55
/** @} */

/**
 * @brief Length of a beam frame, with its home ID hash.
 *
 * @param rate Data rate.
 * @return Bytes.
 */
static inline uint16_t pSubG_zw_beam_size(pSubG_zw_rate_t rate) {
  return (rate == PSUBG_ZW_LR1) ? PSUBG_ZW_BEAM_SIZE_LR : PSUBG_ZW_BEAM_SIZE;
}

/** Shortest preamble of a singlecast frame, in bytes (G.9959 Table 7-10, configuration 2). */
extern const uint16_t pSubG_zw_preamble_bytes[PSUBG_ZW_N_RATES];
/** Shortest preamble of a beam frame, in bytes (G.9959 Table 7-10). R1 has no beams. */
extern const uint16_t pSubG_zw_beam_preamble_bytes[PSUBG_ZW_N_RATES];
/** Data rates in bits per second. */
extern const uint32_t pSubG_zw_bit_rate[PSUBG_ZW_N_RATES];

/**
 * @brief Time some bits take.
 *
 * @param rate Data rate.
 * @param bits How many bits.
 * @return Microseconds, rounded up.
 */
uint32_t pSubG_zw_bits_to_us(pSubG_zw_rate_t rate, uint32_t bits);

/**
 * @brief Fill in a transmission request for a frame which is sent once.
 *
 * To send it repeatedly set afterwards packet_period to packet_duration, and end_time to
 * start_time plus as many packet_period as desired.
 *
 * @param tx The request; everything is overwritten. It has no abort nor recheck time.
 * @param start When the preamble starts.
 * @param rate Data rate.
 * @param freq Center frequency, in Hz, including @ref PSUBG_ZW_R1_FREQ_OFFSET.
 * @param power_dBm Transmit power.
 * @param preamble_bits Length of the preamble.
 * @param psdu_size Bytes after the start of frame, including the FCS if there is one.
 */
void pSubG_zw_fill_tx(pSubG_tx_t *tx, bs_time_t start, pSubG_zw_rate_t rate, pSubG_freq_t freq,
                      double power_dBm, uint32_t preamble_bits, uint16_t psdu_size);

/**
 * @brief Fill in one of the channels of a reception request.
 *
 * The dwell time is just enough to detect a preamble, so that a receiver which hops over the
 * channels of any region finds even the shortest one (G.9959 Table 7-10).
 *
 * @param ch The channel; everything is overwritten.
 * @param rate Data rate.
 * @param freq Center frequency, in Hz, including @ref PSUBG_ZW_R1_FREQ_OFFSET.
 */
void pSubG_zw_fill_rx_channel(pSubG_rx_channel_t *ch, pSubG_zw_rate_t rate, pSubG_freq_t freq);

/**
 * @brief Time a brief check for a beam must listen for on one channel to be sure to find one.
 *
 * @param rate Data rate of the beam.
 * @return Microseconds.
 */
uint32_t pSubG_zw_beam_check_us(pSubG_zw_rate_t rate);

/**
 * @brief Append the frame check sequence (G.9959 clauses 8.1.3.8 and 8.1.3.9).
 *
 * @param rate Data rate.
 * @param psdu The frame, with room for @ref PSUBG_ZW_MAX_FCS more bytes.
 * @param size Its length without FCS.
 * @return Its length with FCS.
 */
uint16_t pSubG_zw_add_fcs(pSubG_zw_rate_t rate, uint8_t *psdu, uint16_t size);

/**
 * @brief Check the frame check sequence at the end of a frame.
 *
 * @param rate Data rate.
 * @param psdu The frame.
 * @param size Its length with FCS.
 * @return Its length without FCS, or -1 if the FCS is wrong.
 */
int pSubG_zw_check_fcs(pSubG_zw_rate_t rate, const uint8_t *psdu, uint16_t size);

/**
 * @brief Whether some received bytes are a beam frame (G.9959 clause 8.1.3.10).
 *
 * @param rate Data rate.
 * @param packet The bytes.
 * @param size How many.
 */
static inline bool pSubG_zw_is_beam(pSubG_zw_rate_t rate, const uint8_t *packet, uint16_t size) {
  return ((size == pSubG_zw_beam_size(rate)) ||
          ((rate != PSUBG_ZW_LR1) && (size == PSUBG_ZW_BEAM_SIZE_NO_HASH))) &&
         (packet[0] == PSUBG_ZW_BEAM_TAG);
}

#ifdef __cplusplus
}
#endif

#endif
