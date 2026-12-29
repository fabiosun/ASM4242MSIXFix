# ASM4242MSIXFix

Makes **USB devices** work under macOS on the USB4 Type-C ports of the ASUS ROG Crosshair X870E Hero (ASMedia ASM4242, USB controller `1b21:2426`).

> **Experimental.** Tested on one PC only. It does **not** add USB4 or Thunderbolt tunnelling. Test from a USB stick with a copy of your EFI, at your own risk.

## Tested
macOS Tahoe, OpenCore 1.0.8, kext 2.1.0.

| Test | Result |
|---|---|
| Cold plug, USB stick (DataTraveler microDuo 3C) and LaCie d2 Professional | Works |
| Hot plug, same two devices | Works |
| LaCie d2 link speed | 10 Gb/s with a suitable cable (about 170 MB/s, informal) |
| Same drive with an iPhone charging cable | 480 Mb/s only |

## The problem
The controller timed out on its first command and was powered off, so no device appeared.

1. **MSI is not delivered**, while MSI-X is. macOS normally picks MSI for this kind of device.
2. **Apple's driver posts transfer events on interrupter 1** but services only one vector. MSI-X table entry 1 led nowhere, so each read waited several seconds.

## The fix
- Requests one MSI-X vector with `configureInterrupts`, then lets a normal driver attach.
- Every 50 ms, makes MSI-X table entries 1-7 match entry 0.
- Attaches Apple's generic `AppleUSBXHCIPCI` driver (kept from testing; not verified whether still required).

## Build and install
```bash
xcode-select --install
make
```
Copy `build/ASM4242MSIXFix.kext` to `EFI/OC/Kexts/`, add it to `config.plist` (ProperTree: OC Snapshot) and check it is enabled. Header warnings during the build are normal.

Check:
```bash
kmutil showloaded | grep ASM4242
ioreg -rxl -w0 -n UXHC | grep '"IOClass"'
```
The controller may have a different ACPI name on other boards. To roll back, disable the kext.

## Not done / not tested
- [ ] Sleep and wake
- [ ] Systematic test of both ports and both connector orientations
- [ ] Long transfers with checksums, hubs, several devices
- [ ] Proper benchmarks
- [ ] USB4 / Thunderbolt PCIe tunnels (not working)
- [ ] DisplayPort over Type-C
- [ ] Other ASM4242 boards

Known limitations: the MSI-X table offset (0x2000) and PCI capability offsets are hardcoded, and the kext polls instead of hooking the driver.

Reports from other ASM4242 boards are welcome: open an issue with board, macOS version and the output of the check commands (remove serial numbers).

## Credits
This project started from [OpenUSB4](https://github.com/yuanshuai2017/OpenUSB4) by Yuan Shuai (BSD-3-Clause). The `Makefile` and `info.c` are adapted from it (see `LICENSE-OpenUSB4`). The fix in `ASM4242MSIXFix.cpp` is independent code and uses no OpenUSB4 driver code.

Developed and tested with the help of Claude (Anthropic). A full guide is in `docs/`.
