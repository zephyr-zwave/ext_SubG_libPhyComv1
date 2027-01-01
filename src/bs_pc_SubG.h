/*
 * Copyright 2018 Oticon A/S
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Device and phy sides of the sub-GHz phy communication (derived from
 *        ext_2G4_libPhyComv1, whose "_nc_b" calls these are: no callbacks, blocking).
 */
#ifndef BS_PC_SUBG_H
#define BS_PC_SUBG_H

#include "bs_pc_base.h"
#include "bs_pc_SubG_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name Device side
 *
 * One connection per process.
 * shortcut: one phy connection per process, add the state argument of the 2G4 library's "_s_"
 * calls when a device needs two radios.
 *
 * The request and provide calls return -1 if the phy disconnected (the device must then stop
 * using the connection), or the header of the phy's response:
 *  - PSUBG_MSG_TX_END, PSUBG_MSG_RX_END or PSUBG_MSG_CCA_END: the transaction ended, the done
 *    structure is filled, and a new one can start.
 *  - PSUBG_MSG_ABORTREEVAL: the recheck time came. The device must call
 *    pSubG_dev_provide_new_abort_nc_b(), which returns in the same way.
 *
 * The done structure and buffer must stay valid until the transaction ends.
 * @{
 */

/**
 * @brief Connect to the phy.
 *
 * @param d Number of this device in the phy.
 * @param s Simulation id.
 * @param p Phy id.
 * @return 0 when connected, -1 otherwise.
 */
int pSubG_dev_initcom_nc(uint d, const char *s, const char *p);

/** @brief Disconnect from the phy and let the simulation go on. */
void pSubG_dev_disconnect_nc(void);

/** @brief Disconnect from the phy and end the simulation. */
void pSubG_dev_terminate_nc(void);

/**
 * @brief Wait until a point in time.
 *
 * @param wait_s Until when.
 * @return 0 when it came, -1 if the phy disconnected.
 */
int pSubG_dev_req_wait_nc_b(pb_wait_t *wait_s);

/**
 * @brief Transmit.
 *
 * @param tx_s The transmission.
 * @param packet Its content.
 * @param tx_done_s Where the response goes.
 * @return See above.
 */
int pSubG_dev_req_tx_nc_b(const pSubG_tx_t *tx_s, const uint8_t *packet,
                          pSubG_tx_done_t *tx_done_s);

/**
 * @brief Receive.
 *
 * @param rx_s The reception.
 * @param channels Its n_channels channels.
 * @param rx_done_s Where the response goes.
 * @param buf Where the packet goes.
 * @param size Size of @p buf. It is an error if the packet does not fit.
 * @return See above.
 */
int pSubG_dev_req_rx_nc_b(const pSubG_rx_t *rx_s, const pSubG_rx_channel_t *channels,
                          pSubG_rx_done_t *rx_done_s, uint8_t *buf, size_t size);

/**
 * @brief Measure the power on a channel.
 *
 * @param cca_s The measurement.
 * @param cca_done_s Where the response goes.
 * @return See above.
 */
int pSubG_dev_req_cca_nc_b(const pSubG_cca_t *cca_s, pSubG_cca_done_t *cca_done_s);

/**
 * @brief Answer a PSUBG_MSG_ABORTREEVAL.
 *
 * @param abort_s The new times; neither may have passed.
 * @return See above.
 */
int pSubG_dev_provide_new_abort_nc_b(const pSubG_abort_t *abort_s);

/** @} */

/** @name Phy side @{ */

/**
 * @brief Create the connections and wait for all devices to connect.
 *
 * @param s Simulation id.
 * @param p Phy id.
 * @param n Number of devices.
 */
void pSubG_phy_initcom(const char *s, const char *p, uint n);

/** @brief Disconnect all devices. */
void pSubG_phy_disconnect_all_devices(void);

/**
 * @brief Wait for the next request of a device.
 *
 * @param d The device.
 * @return The message header.
 */
pc_header_t pSubG_phy_get_next_request(uint d);

/**
 * @brief Pick what follows a message header.
 *
 * @param d The device.
 * @param b Where to put it.
 * @param size Bytes to pick. The simulation ends if the device sends less.
 */
void pSubG_phy_get(uint d, void *b, size_t size);

/**
 * @brief Respond to a wait.
 *
 * @param d The device.
 */
void pSubG_phy_resp_wait(uint d);

/**
 * @brief Respond to a transmission.
 *
 * @param d The device.
 * @param tx_done_s The response.
 */
void pSubG_phy_resp_tx(uint d, const pSubG_tx_done_t *tx_done_s);

/**
 * @brief Respond to a reception.
 *
 * @param d The device.
 * @param rx_done_s The response.
 * @param packet Its packet_size bytes.
 */
void pSubG_phy_resp_rx(uint d, const pSubG_rx_done_t *rx_done_s, const uint8_t *packet);

/**
 * @brief Respond to a clear channel assessment.
 *
 * @param d The device.
 * @param cca_done_s The response.
 */
void pSubG_phy_resp_cca(uint d, const pSubG_cca_done_t *cca_done_s);

/**
 * @brief Ask a device for new abort times and wait for them.
 *
 * @param d The device.
 * @param abort_s Where they go.
 * @return 0 if they came, or the header the device sent instead: PB_MSG_DISCONNECT or
 *         PB_MSG_TERMINATE.
 */
int pSubG_phy_get_new_abort(uint d, pSubG_abort_t *abort_s);

/** @} */

#ifdef __cplusplus
}
#endif

#endif
