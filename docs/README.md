# ext_SubG_libPhyComv1

Communication library between the devices and the physical layer simulation
[ext_SubG_phy_v1](https://github.com/Yagoor/ext_SubG_phy_v1), on top of BabbleSim's libPhyComv1.
It is to the sub-GHz phy what `ext_2G4_libPhyComv1` is to the 2.4 GHz one.

It builds `libSubGPhyComv1.{a,so}` (and their 32 bit versions), with

| Header | Content |
|---|---|
| `bs_pc_SubG.h` | Calls of the device and of the phy |
| `bs_pc_SubG_types.h` | Messages |
| `bs_pc_SubG_modulations.h` | Modulations |
| `bs_pc_SubG_utils.h` | Conversions of the power levels |
| `bs_pc_SubG_zwave.h` | Z-Wave (ITU-T G.9959) frame timing and frame check sequence, so that all Z-Wave device models agree on them |

## The components

| Component | Output | Follows |
|---|---|---|
| ext_SubG_libPhyComv1 | `lib/libSubGPhyComv1.a` | ext_2G4_libPhyComv1 |
| ext_SubG_phy_v1 | `bin/bs_SubG_phy_v1` | ext_2G4_phy_v1 |
| ext_SubG_modem_ZWave_simple | `lib/lib_SubGModem_ZWave_simple.so` | ext_2G4_modem_BLE_simple |
| ext_SubG_channel_multiatt | `lib/lib_SubGChannel_multiatt.so` | ext_2G4_channel_multiatt |
| ext_SubG_device_script | `bin/bs_device_SubG_script` | ext_2G4_device_playback |
| ext_rail_hw_models | `lib/librail_hw_models.a` | ext_nRF_hw_models |

## Protocol

Each device is a process connected to the phy with a pair of FIFOs (see libPhyComv1). A device
always has exactly one request pending; the phy's time only advances when all devices do. Times are
absolute, in microseconds. Something from time *a* to *b* occupies microseconds *a*..*b*-1.

| Request | Followed by | Response | Followed by |
|---|---|---|---|
| `PB_MSG_WAIT` | `pb_wait_t` | `PB_MSG_WAIT_END` | |
| `PSUBG_MSG_TX` | `pSubG_tx_t`, packet | `PSUBG_MSG_TX_END` | `pSubG_tx_done_t` |
| `PSUBG_MSG_RX` | `pSubG_rx_t`, `n_channels` × `pSubG_rx_channel_t` | `PSUBG_MSG_RX_END` | `pSubG_rx_done_t`, packet |
| `PSUBG_MSG_CCA` | `pSubG_cca_t` | `PSUBG_MSG_CCA_END` | `pSubG_cca_done_t` |
| `PB_MSG_DISCONNECT` | | | |
| `PB_MSG_TERMINATE` | | | |

### Abort and recheck

As in the 2.4 GHz phy, a TX, RX or CCA carries an *abort time*, in which it ends early, and a
*recheck time*. When the recheck time comes the phy sends `PSUBG_MSG_ABORTREEVAL`, and the device
responds `PSUBG_MSG_RERESP_ABORTREEVAL` with a new `pSubG_abort_t`. A device which simulates an MCU
sets the recheck time to its next event, and so can run its software while the radio is busy, and
decide to stop it.

### Transmission

A packet is a preamble, a sync word and `packet_size` bytes of content. With `packet_period` set
the same packet is sent again and again until `end_time`. A wake-up beam of a second is thus a
single transaction, and costs nothing to those who do not listen.

### Reception

The receiver listens to one channel, or hops over up to 8, each with its own modulation, sync word
and dwell time. The hops are not messages: the phy works out from the hop schedule when a hopping
receiver first visits the channel of a transmission during its preamble. It synchronizes if at
that time there is at least `min_preamble` left, the modem model says so, and there are no more
than `sync_threshold` bit errors until the end of the sync word. If it does not, it goes on looking
for another packet, or for the next repetition of the same one.

A reception ends with

* `PSUBG_RXSTATUS_OK`: the packet came without errors; it follows.
* `PSUBG_RXSTATUS_PACKET_ERROR`: it had bit errors, or was aborted midway. The packet
  follows (uncorrupted) only if the phy runs with `-crcerr_data`.
* `PSUBG_RXSTATUS_NOSYNC`: nothing was received in `scan_duration` or before the abort time.

There is no "address found" step as in the 2.4 GHz phy: a device does not get a say between the
sync word and the end of the packet, other than through the abort.

### Clear channel assessment

The power on the channel, through the receive filter of the given modulation, is measured every
`scan_period`. There is no separate RSSI request: a CCA of `scan_duration` 1 is one.

## Building

Place it in the `components` folder of a BabbleSim installation and run `make everything` there.
It is tested with the tests of ext_SubG_phy_v1.

BabbleSim builds the libraries of devices also for 32 bits. Compilers without `-m32`, like that of
Linux on arm64, cannot; see the README of ext_SubG_phy_v1 for a way around it.

## Attribution

Derived from BabbleSim's
[ext_2G4_libPhyComv1](https://github.com/BabbleSim/ext_2G4_libPhyComv1), Copyright Oticon A/S,
licensed under Apache-2.0, as this is: see [LICENSE](LICENSE).
