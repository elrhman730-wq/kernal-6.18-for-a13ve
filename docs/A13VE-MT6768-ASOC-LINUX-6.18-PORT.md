# A13VE MT6768 ASoC source staging

The vendor A13VE source includes a dedicated MT6768 AFE/ASoC platform and an MT6358 machine driver. These sources have been staged under `ports/linux-6.18/vendor/mtk-audio/`:

- `mt6768/`: MT6768 AFE clocks, PCM, I2S/TDM/PCM DAIs, GPIO, controls, interconnect and MT6358 machine driver.
- `common/`: MediaTek AFE platform/FE-DAI, SRAM manager, mmap-ION, speaker-amp helper and related support.
- `audio_dsp/`, `scp_spk/`, `include/`: vendor DSP, SCP speaker and MCDI dependencies.

The Linux 6.18 baseline has native MT6358 codec support and the new AW88230 codec candidate is independently buildable. It does not contain a drop-in MT6768 AFE/machine driver. The vendor AFE still depends on legacy DSP/SCP/ION/MCDI APIs and its own SRAM and speaker-amplifier framework. It is staged but not yet wired into upstream Kbuild; the source must be ported to the Linux 6.18 ASoC/AFE APIs before it can be considered functional.

A13VE board evidence: the MT6358 PMIC machine driver is the intended platform codec, and the external AW88230 speaker amplifier is on I2C6 at address 0x34, with `sound-dai` referenced from the `sound` node. The AW88230 codec driver verifies product ID 0x2308 before binding. The ACF calibration/firmware and complete AFE/DAI routing still need integration and runtime validation.
