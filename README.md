# nrio-usb-disk

Open source USB mass storage tool for Slot-1 NDS cartridges in conjunction with the NRIO/DS Linker Writer Slot-2 cartridge.

Improvements over the official tool, uDisk:

* Works with any DLDI-compatible Slot-1 cartridge (including >16K DLDI)
* Works with early "D12" boards (the final release of uDisk has unreliable behaviour on them)
* Improved file transfer rate:
  * ~10-20% on D14 boards
  * ~100%+ on D12 boards
* Based on [an USB stack that's not two decades out of date](https://docs.tinyusb.org/en/latest/)

More information about the NRIO/DS Linker Writer is available [here](https://wiki.asie.pl/doku.php?id=notes:flashcart:ds_linker_writer).

## Build with BlocksDS

| Command | File | Storage |
| --- | --- | --- |
| `make nrio` | `nrio-usb-disk-nrio.nds` | Built-in N-Card driver |
| `make` | `nrio-usb-disk.nds` | Loader-supplied DLDI |
| `make dspico` | `nrio-usb-disk-dspico.nds` | Integrated DSPico |

The N-Card version uses the linked filesystem driver from
[nrioTool 5f89a6c](https://github.com/ApacheThunder/nrioTool/tree/5f89a6c/arm9/nrio-driver).
It keeps the BlocksDS memory placement and the USB app's own callbacks.
No external DLDI patch is needed. The app exposes the logical disk, including
write access. Use a DS or DS Lite with a compatible Slot-2 USB writer.
Back up the cart before testing. If the computer prompts to format or
repair the drive, cancel. Eject on the computer before disconnecting.

Run `sh tests/run.sh` on Linux to exercise the mass-storage callbacks and
driver with simulated NAND. These checks do not measure speed or test the
physical USB writer.

## Shared USB image

Run these commands in this repository with both consumer trees available.

```sh
make nrio
python3 tools/sync-usb.py /path/to/XuluMenu /path/to/nrioTool
python3 tools/sync-usb.py --check /path/to/XuluMenu /path/to/nrioTool
```

The two copies are identical NDS images. XuluDisk compresses the raw
`arm9/binaries/nriousb.srl` during its split build. nrioTool embeds
`data/usb_mount.bin` directly. Rebuild the firmware and update nrioTool's
release fingerprints when changing the USB build. The volume checks
come from the nrioTool USB mount companion in DLDI-REA-Decomp. The
existing FAT extent must fit the integrated driver's sector limit.

## License

MIT
