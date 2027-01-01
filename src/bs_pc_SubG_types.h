/*
 * Copyright 2018 Oticon A/S
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Messages between the devices and the sub-GHz phy (derived from ext_2G4_libPhyComv1).
 *
 * See docs/README.md for the protocol. All times are absolute, in microseconds of phy time, and
 * all intervals are half open: something that lasts from 10 to 20 occupies microseconds 10..19.
 */
#ifndef BS_PC_SUBG_TYPES_H
#define BS_PC_SUBG_TYPES_H

#include "bs_types.h"
#include "bs_pc_base_types.h"
#include "bs_pc_SubG_modulations.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @name Device to phy message headers (beyond the PB_MSG_* ones of libPhyComv1) @{ */
/** Transmit: followed by a pSubG_tx_t and packet_size bytes. */
#define PSUBG_MSG_TX                 0x02
/** Receive: followed by a pSubG_rx_t and n_channels pSubG_rx_channel_t. */
#define PSUBG_MSG_RX                 0x03
/** Measure the power on a channel: followed by a pSubG_cca_t. */
#define PSUBG_MSG_CCA                0x04
/** Response to PSUBG_MSG_ABORTREEVAL: followed by a pSubG_abort_t. */
#define PSUBG_MSG_RERESP_ABORTREEVAL 0x05
/** @} */

/** @name Phy to device message headers @{ */
/** The transmission ended: followed by a pSubG_tx_done_t. */
#define PSUBG_MSG_TX_END      0x100
/** The reception ended: followed by a pSubG_rx_done_t and packet_size bytes. */
#define PSUBG_MSG_RX_END      0x101
/** The measurement ended: followed by a pSubG_cca_done_t. */
#define PSUBG_MSG_CCA_END     0x102
/** The recheck time came: the phy waits for a PSUBG_MSG_RERESP_ABORTREEVAL. */
#define PSUBG_MSG_ABORTREEVAL 0x103
/** @} */

/** Most channels a receiver can hop over in one request. */
#define PSUBG_RX_MAX_CHANNELS 8

/** Biggest packet, in bytes. */
#define PSUBG_MAX_PACKET_SIZE 2048

/** Scan duration of a receiver which only stops when it receives something or is aborted. */
#define PSUBG_RX_SCAN_FOREVER UINT32_MAX

/** Carrier frequency, in Hz. */
typedef uint32_t pSubG_freq_t;
/** One of PSUBG_MOD_*. */
typedef uint16_t pSubG_modulation_t;
/** Power, in dBm, as a 8.8 signed fixed point value. */
typedef int16_t pSubG_power_t;
/** Measured power, in dBm, as a 16.16 signed fixed point value. */
typedef int32_t pSubG_rssi_power_t;
/** Sync word or start of frame. A receiver syncs only to the one it looks for. */
typedef uint64_t pSubG_address_t;

/** When a transaction is aborted, and when the phy asks the device about it again. */
typedef struct __attribute__ ((packed)) {
  /** The transaction ends here (TIME_NEVER: it is not aborted). */
  bs_time_t abort_time;
  /** The phy asks for a new pSubG_abort_t here (TIME_NEVER: it does not). */
  bs_time_t recheck_time;
} pSubG_abort_t;

/** What a transmitter or receiver is tuned to. */
typedef struct __attribute__ ((packed)) {
  /** One of PSUBG_MOD_*. */
  pSubG_modulation_t modulation;
  /** Carrier frequency. */
  pSubG_freq_t center_freq;
} pSubG_radioparams_t;

/** Transmission request. */
typedef struct __attribute__ ((packed)) {
  /** First microsecond with power on air: the start of the preamble. */
  bs_time_t start_time;
  /** End of the power on air; at least one packet later. */
  bs_time_t end_time;
  /** When to stop early. */
  pSubG_abort_t abort;
  /** Sync word after the preamble. */
  pSubG_address_t phy_address;
  /** Channel and modulation. */
  pSubG_radioparams_t radio_params;
  /** Transmit power plus antenna gain. */
  pSubG_power_t power_level;
  /** Data rate, in bits per second. */
  uint32_t bit_rate;
  /** Length of the preamble, in microseconds. */
  uint32_t preamble_duration;
  /** Length of the sync word, in microseconds. */
  uint32_t sync_duration;
  /** Length of the packet (preamble, sync word and content), in microseconds. */
  uint32_t packet_duration;
  /**
   * 0 to send the packet once. Otherwise it is sent again every packet_period microseconds
   * until end_time: this makes a wake-up beam one single transaction.
   */
  uint32_t packet_period;
  /** Bytes of packet content which follow this structure. */
  uint16_t packet_size;
} pSubG_tx_t;

/** Transmission response. */
typedef struct __attribute__ ((packed)) {
  /** When it ended. */
  bs_time_t end_time;
} pSubG_tx_done_t;

/** One of the channels a receiver listens to. */
typedef struct __attribute__ ((packed)) {
  /** Channel and modulation. */
  pSubG_radioparams_t radio_params;
  /** Sync word to look for. */
  pSubG_address_t phy_address;
  /**
   * How long the receiver stays on this channel before it hops to the next, in microseconds.
   * It only stays longer if there is a preamble during all of it. Ignored with one channel.
   */
  uint32_t dwell_time;
  /** Preamble it still needs before the sync word to synchronize, in microseconds. */
  uint32_t min_preamble;
} pSubG_rx_channel_t;

/** Reception request. */
typedef struct __attribute__ ((packed)) {
  /** When the receiver is on, on the first channel. */
  bs_time_t start_time;
  /** For how long it looks for a packet, in microseconds, or PSUBG_RX_SCAN_FOREVER. */
  uint32_t scan_duration;
  /** When to stop early. */
  pSubG_abort_t abort;
  /** Receiver antenna gain. */
  pSubG_power_t antenna_gain;
  /** Most bit errors tolerated in the last min_preamble of the preamble plus the sync word. */
  uint16_t sync_threshold;
  /** Channels which follow this structure: 1..PSUBG_RX_MAX_CHANNELS, hopped over in order. */
  uint8_t n_channels;
} pSubG_rx_t;

/** How a reception ended. */
typedef enum {
  /** A packet came without errors. */
  PSUBG_RXSTATUS_OK = 0,
  /** A packet came with bit errors, or the reception was aborted in the middle of it. */
  PSUBG_RXSTATUS_PACKET_ERROR = 1,
  /** No packet in all the scan duration, or before the abort time. */
  PSUBG_RXSTATUS_NOSYNC = 2,
} pSubG_rx_status_t;

/** Reception response. */
typedef struct __attribute__ ((packed)) {
  /** End of the sync word. */
  bs_time_t rx_time_stamp;
  /** When the reception ended. */
  bs_time_t end_time;
  /** One of pSubG_rx_status_t. */
  uint8_t status;
  /** Index of the channel the packet came on. */
  uint8_t channel;
  /** Power measured at the end of the sync word. */
  pSubG_rssi_power_t rssi;
  /** Bytes of packet content which follow this structure. */
  uint16_t packet_size;
} pSubG_rx_done_t;

/** Clear channel assessment (power measurement) request. */
typedef struct __attribute__ ((packed)) {
  /** First measurement. */
  bs_time_t start_time;
  /** For how long to measure, in microseconds. */
  uint32_t scan_duration;
  /** Time between measurements, in microseconds. */
  uint32_t scan_period;
  /** When to stop early. */
  pSubG_abort_t abort;
  /** Receiver antenna gain. */
  pSubG_power_t antenna_gain;
  /** Channel, and modulation whose receive filter applies. */
  pSubG_radioparams_t radio_params;
  /** The channel is busy if a measurement is at or over this. */
  pSubG_rssi_power_t rssi_threshold;
  /** Not 0 to end as soon as the channel is found busy. */
  uint8_t stop_when_found;
} pSubG_cca_t;

/** Clear channel assessment response. */
typedef struct __attribute__ ((packed)) {
  /** When it ended. */
  bs_time_t end_time;
  /** Average power (of the milliwatts, not of the dBm). */
  pSubG_rssi_power_t RSSI_ave;
  /** Highest power. */
  pSubG_rssi_power_t RSSI_max;
  /** Not 0 if any measurement was at or over the threshold. */
  uint8_t rssi_overthreshold;
} pSubG_cca_done_t;

#ifdef __cplusplus
}
#endif

#endif
