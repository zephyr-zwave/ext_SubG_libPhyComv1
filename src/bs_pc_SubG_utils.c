/*
 * Copyright 2018 Oticon A/S
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Conversions of the power levels (derived from ext_2G4_libPhyComv1).
 */
#include "bs_pc_SubG_utils.h"
#include "bs_utils.h"

/** One dB in the 8.8 format. */
#define POWER_ONE 256.0
/** One dB in the 16.16 format. */
#define RSSI_ONE 65536.0

pSubG_power_t pSubG_power_from_d(double dBm) {
  return BS_MAX(INT16_MIN, BS_MIN(INT16_MAX, dBm * POWER_ONE));
}

double pSubG_power_to_d(pSubG_power_t power) {
  return power / POWER_ONE;
}

pSubG_rssi_power_t pSubG_RSSI_value_from_dBm(double dBm) {
  return BS_MAX(INT32_MIN, BS_MIN(INT32_MAX, dBm * RSSI_ONE));
}

double pSubG_RSSI_value_to_dBm(pSubG_rssi_power_t value) {
  return value / RSSI_ONE;
}
