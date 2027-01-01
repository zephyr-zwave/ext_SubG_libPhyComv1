/*
 * Copyright 2018 Oticon A/S
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Device side of the sub-GHz phy communication (derived from ext_2G4_libPhyComv1).
 */
#include "bs_pc_SubG.h"
#include "bs_tracing.h"

/** Everything about the connection to the phy and the ongoing transaction. */
static struct {
  /** Connection. */
  pb_dev_state_t pb;
  /** Header which ends the ongoing transaction, or 0 if there is none. */
  pc_header_t ongoing;
  /** The phy waits for a new abort structure. */
  bool abort_reeval;
  /** Where the response goes. */
  void *done;
  /** Its size. */
  size_t done_size;
  /** Where the received packet goes. */
  uint8_t *buf;
  /** Its size. */
  size_t buf_size;
} dev;

int pSubG_dev_initcom_nc(uint d, const char *s, const char *p) {
  return pb_dev_init_com(&dev.pb, d, s, p);
}

void pSubG_dev_disconnect_nc(void) {
  pb_dev_disconnect(&dev.pb);
}

void pSubG_dev_terminate_nc(void) {
  pb_dev_terminate(&dev.pb);
}

int pSubG_dev_req_wait_nc_b(pb_wait_t *wait_s) {
  return pb_dev_request_wait_block(&dev.pb, wait_s);
}

/**
 * @brief Wait for the phy's next message and act on it.
 *
 * @return Its header, or -1 if the phy disconnected.
 */
static int get_response(void) {
  pc_header_t header;

  if (pb_dev_read(&dev.pb, &header, sizeof(header)) == -1) {
    return -1;
  }
  if (header == PSUBG_MSG_ABORTREEVAL) {
    dev.abort_reeval = true;
    return header;
  }
  if (header == PB_MSG_DISCONNECT) {
    pb_dev_clean_up(&dev.pb);
    return -1;
  }
  if (header != dev.ongoing) {
    INVALID_RESP(header);
  }
  dev.ongoing = 0;
  if (pb_dev_read(&dev.pb, dev.done, dev.done_size) == -1) {
    return -1;
  }
  if (header == PSUBG_MSG_RX_END) {
    size_t size = ((pSubG_rx_done_t *)dev.done)->packet_size;

    if (size > dev.buf_size) {
      bs_trace_error_time_line("Received a packet of %zu bytes, but the buffer has only %zu\n",
                               size, dev.buf_size);
    }
    if ((size > 0) && (pb_dev_read(&dev.pb, dev.buf, size) == -1)) {
      return -1;
    }
  }
  return header;
}

/**
 * @brief Note down a new transaction.
 *
 * @param end_header Header which will end it.
 * @param done Where its response goes.
 * @param done_size Size of the response.
 */
static void start_transaction(pc_header_t end_header, void *done, size_t done_size) {
  if (dev.ongoing != 0) {
    bs_trace_error_time_line("Tried to start a transaction while another one was ongoing\n");
  }
  dev.ongoing = end_header;
  dev.abort_reeval = false;
  dev.done = done;
  dev.done_size = done_size;
}

int pSubG_dev_req_tx_nc_b(const pSubG_tx_t *tx_s, const uint8_t *packet,
                          pSubG_tx_done_t *tx_done_s) {
  CHECK_CONNECTED(dev.pb.connected);
  start_transaction(PSUBG_MSG_TX_END, tx_done_s, sizeof(*tx_done_s));
  pb_send_msg(dev.pb.ff_dtp, PSUBG_MSG_TX, (void *)tx_s, sizeof(*tx_s));
  if (tx_s->packet_size > 0) {
    pb_send_payload(dev.pb.ff_dtp, (void *)packet, tx_s->packet_size);
  }
  return get_response();
}

int pSubG_dev_req_rx_nc_b(const pSubG_rx_t *rx_s, const pSubG_rx_channel_t *channels,
                          pSubG_rx_done_t *rx_done_s, uint8_t *buf, size_t size) {
  CHECK_CONNECTED(dev.pb.connected);
  start_transaction(PSUBG_MSG_RX_END, rx_done_s, sizeof(*rx_done_s));
  dev.buf = buf;
  dev.buf_size = size;
  pb_send_msg(dev.pb.ff_dtp, PSUBG_MSG_RX, (void *)rx_s, sizeof(*rx_s));
  pb_send_payload(dev.pb.ff_dtp, (void *)channels, rx_s->n_channels * sizeof(*channels));
  return get_response();
}

int pSubG_dev_req_cca_nc_b(const pSubG_cca_t *cca_s, pSubG_cca_done_t *cca_done_s) {
  CHECK_CONNECTED(dev.pb.connected);
  start_transaction(PSUBG_MSG_CCA_END, cca_done_s, sizeof(*cca_done_s));
  pb_send_msg(dev.pb.ff_dtp, PSUBG_MSG_CCA, (void *)cca_s, sizeof(*cca_s));
  return get_response();
}

int pSubG_dev_provide_new_abort_nc_b(const pSubG_abort_t *abort_s) {
  CHECK_CONNECTED(dev.pb.connected);
  if (!dev.abort_reeval) {
    bs_trace_error_time_line("Tried to provide new abort times which the phy did not ask for\n");
  }
  dev.abort_reeval = false;
  pb_send_msg(dev.pb.ff_dtp, PSUBG_MSG_RERESP_ABORTREEVAL, (void *)abort_s, sizeof(*abort_s));
  return get_response();
}
