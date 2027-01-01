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
#ifndef BS_PC_SUBG_UTILS_H
#define BS_PC_SUBG_UTILS_H

#include "bs_pc_SubG_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Power level of a request from dBm, saturated to its range. */
pSubG_power_t pSubG_power_from_d(double dBm);
/** @brief dBm from the power level of a request. */
double pSubG_power_to_d(pSubG_power_t power);
/** @brief Measured power from dBm, saturated to its range. */
pSubG_rssi_power_t pSubG_RSSI_value_from_dBm(double dBm);
/** @brief dBm from a measured power. */
double pSubG_RSSI_value_to_dBm(pSubG_rssi_power_t value);

#ifdef __cplusplus
}
#endif

#endif
