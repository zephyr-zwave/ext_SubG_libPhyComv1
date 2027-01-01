/*
 * Copyright 2018 Oticon A/S
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Phy side of the sub-GHz phy communication (derived from ext_2G4_phy_v1's p2G4_com.c).
 */
#include <unistd.h>
#include "bs_pc_SubG.h"
#include "bs_tracing.h"

/** The connections. */
static pb_phy_state_t phy;

void pSubG_phy_initcom(const char *s, const char *p, uint n) {
  if (pb_phy_initcom(&phy, s, p, n)) {
    bs_trace_error_line("Cannot establish communication with devices\n");
  }
}

void pSubG_phy_disconnect_all_devices(void) {
  pb_phy_disconnect_devices(&phy);
}

pc_header_t pSubG_phy_get_next_request(uint d) {
  return pb_phy_get_next_request(&phy, d);
}

void pSubG_phy_get(uint d, void *b, size_t size) {
  size_t got = 0;

  if (!pb_phy_is_connected_to_device(&phy, d)) {
    return;
  }
  while (got < size) {
    ssize_t n = read(phy.ff_dtp[d], (uint8_t *)b + got, size - got);

    if (n <= 0) {
      /* Most likely the device crashed */
      bs_trace_warning_line("Low level communication with device %u broken "
                            "(tried to get %zu got %zu bytes)\n", d, size, got);
      pb_phy_disconnect_devices(&phy);
      bs_trace_error_line("Exiting\n");
    }
    got += n;
  }
}

/**
 * @brief Send a message to a device.
 *
 * @param d The device.
 * @param header Message header.
 * @param s Message content.
 * @param size Its size.
 */
static void send_msg(uint d, pc_header_t header, const void *s, size_t size) {
  if (pb_phy_is_connected_to_device(&phy, d)) {
    pb_send_msg(phy.ff_ptd[d], header, (void *)s, size);
  }
}

void pSubG_phy_resp_wait(uint d) {
  pb_phy_resp_wait(&phy, d);
}

void pSubG_phy_resp_tx(uint d, const pSubG_tx_done_t *tx_done_s) {
  send_msg(d, PSUBG_MSG_TX_END, tx_done_s, sizeof(*tx_done_s));
}

void pSubG_phy_resp_rx(uint d, const pSubG_rx_done_t *rx_done_s, const uint8_t *packet) {
  send_msg(d, PSUBG_MSG_RX_END, rx_done_s, sizeof(*rx_done_s));
  if (rx_done_s->packet_size > 0) {
    pb_send_payload(phy.ff_ptd[d], (void *)packet, rx_done_s->packet_size);
  }
}

void pSubG_phy_resp_cca(uint d, const pSubG_cca_done_t *cca_done_s) {
  send_msg(d, PSUBG_MSG_CCA_END, cca_done_s, sizeof(*cca_done_s));
}

int pSubG_phy_get_new_abort(uint d, pSubG_abort_t *abort_s) {
  pc_header_t header;

  send_msg(d, PSUBG_MSG_ABORTREEVAL, NULL, 0);
  header = pb_phy_get_next_request(&phy, d); /* Handles disconnections */
  if (header == PSUBG_MSG_RERESP_ABORTREEVAL) {
    pSubG_phy_get(d, abort_s, sizeof(*abort_s));
    return 0;
  }
  if ((header != PB_MSG_DISCONNECT) && (header != PB_MSG_TERMINATE)) {
    bs_trace_error_line("Device %u violated the protocol during an abort reevaluation (%u)\n",
                        d, header);
  }
  return header;
}
