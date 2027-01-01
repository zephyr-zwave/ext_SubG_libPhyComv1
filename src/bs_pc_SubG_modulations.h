/*
 * Copyright 2018 Oticon A/S
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Modulations the sub-GHz phy knows (derived from ext_2G4_libPhyComv1).
 *
 * The phy itself only checks that a transmitter and a receiver use the same one; what each one
 * means for performance is up to the modem models.
 */
#ifndef BS_PC_SUBG_MODULATIONS_H
#define BS_PC_SUBG_MODULATIONS_H

/** An unmodulated or unknown signal, which nobody can receive: a pure interferer. */
#define PSUBG_MOD_CWTONE    0x0
/** Z-Wave R1: FSK, 9.6 kbit/s, Manchester coded (G.9959 Tables 7-2 and 7-4). */
#define PSUBG_MOD_ZWAVE_R1 0x10
/** Z-Wave R2: FSK, 40 kbit/s, NRZ (G.9959 Tables 7-2 and 7-4). */
#define PSUBG_MOD_ZWAVE_R2 0x11
/** Z-Wave R3: GFSK, 100 kbit/s, NRZ (G.9959 Tables 7-2 and 7-4). */
#define PSUBG_MOD_ZWAVE_R3 0x12
/** Z-Wave Long Range LR1: DSSS O-QPSK, 100 kbit/s, 800 kchip/s (5009 clause 5.2). */
#define PSUBG_MOD_ZWAVE_LR1 0x13

#endif
