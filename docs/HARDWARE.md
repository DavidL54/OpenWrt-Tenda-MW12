# Hardware and flash

The investigated board uses a 900 MHz RTL9607C, 256 MiB of RAM and 16 MiB of
SPI NOR flash. Its radios are one RTL8192FU USB device for 2.4 GHz and two
RTL8812FE PCIe devices for 5 GHz. The development console uses 115200 baud, 8N1.

| NOR region | Use in development images |
|---|---|
| `0x000000–0x04ffff` | U-Boot, environment and BSP; protected |
| `0x050000–0xe8ffff` | Tenda wrapper, kernel and initramfs |
| `0xe90000–0xe9ffff` | Configuration journal, slot 0 |
| `0xea0000–0xeaffff` | Configuration journal, slot 1 |
| `0xeb0000–0xffffff` | LOG/CFM/CFG and factory data; protected |

This map describes the development image format. The configuration slots must
not be assumed to be unused in an arbitrary Tenda firmware image.

The NOR driver enforces a second boundary check in its callbacks: each write
or erase operation must remain entirely within an allowed region. Tests cover
every address, boundaries, overflows, protection settings and programming or
readback errors. The driver does not disable the flash chip's protections.
Supported NOR identifiers are W25Q128 (`ef4018`) and BH25Q128 (`684018`).

Storage does not provide two firmware banks. A power loss during a write may
require physical recovery. No generic flashing tool or universal recovery
procedure is provided here.

The DMA guard runs before the U-Boot-to-Linux handoff to stop GMAC activity.
The native restart handler does not write registers when loaded; it registers
the callback used during a kernel restart.

The kernel patches are separate integration components. The DSA tagger and NAPI
patches target their respective development baselines; they do not form a patch
series that can be automatically applied to a clean kernel.
