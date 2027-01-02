# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Eric Molitor
"""Check the ordinary GCC (non-LTO, non-instrumented) CH57x or CH592F build."""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

build = Path(sys.argv[1])
prefix = sys.argv[2]
elf = build / "radio.elf"


def output(tool, *args):
    return subprocess.check_output([prefix + tool, *args], text=True).splitlines()


def require(condition, message):
    if not condition:
        raise SystemExit(message)


def check_imports(names, forbidden):
    for name in names:
        obj = build / "obj" / (name + ".o")
        require(obj.is_file(), "Missing " + obj.name + " in " + build.name)
        imports = output("nm", "-u", obj)
        unexpected = [line.split()[-1] for line in imports
                      if line.strip() and line.split()[-1].startswith(forbidden)]
        require(not unexpected, name + " imports " + ", ".join(sorted(unexpected)))


def check_ram_references(name, exceptions=()):
    """Check direct relocation targets, including local branches and literal pools."""
    obj = build / "obj" / (name + ".o")
    # GNU objdump normally hides the local labels used by RISC-V branches.
    allowed = set(exceptions)
    for line in output("objdump", "--special-syms", "-t", obj):
        if ".ramtext" in line.split():
            allowed.add(line.split()[-1])
    for line in output("objdump", "-r", "-j", ".ramtext", obj):
        fields = line.split()
        if len(fields) != 3 or not fields[1].startswith("R_RISCV_"):
            continue
        if fields[1] in {"R_RISCV_RELAX", "R_RISCV_ALIGN"}:
            continue
        target = fields[2].split("+")[0]
        require(target in allowed, name + " unexpected RAM reference: " + line)


require(sys.argv[3:] in ([], ["CH572D"], ["CH570D"]), "Unknown target")
chip = sys.argv[3] if len(sys.argv) > 3 else "CH592F"
small = chip in ("CH570D", "CH572D")
mode = build.name.removesuffix("-soft")
if chip == "CH570D":
    require(build.name in ("ch570d-secure-soft", "ch570d-secure-battery-soft",
                           "ch570d-keyboard-soft"), "CH570D requires software AES")
    mode = mode.removeprefix("ch570d-")
else:
    require(not mode.startswith("ch570d-"), "Wrong target directory")
symbols = {}
for line in output("nm", "-n", elf):
    fields = line.split()
    if len(fields) == 3:
        symbols[fields[2]] = int(fields[0], 16)

if mode in ("adv", "bench", "echo", "trial", "link"):
    prefixes = ("bleGatt", "bleL2cap", "bleGap", "bleSmp", "bleChannels", "bleLl",
                "bleCrypto", "bleController", "blePeripheral", "nusAtt", "uartApp")
    require(not any(s.startswith(prefixes) for s in symbols),
            "Unexpected BLE host or owner in raw radio image")
if mode in ("peripheral", "secure", "secure-soak", "secure-battery", "keyboard"):
    # Allow the demo to start the owner. Only the binding drives timed exchanges.
    check_imports(("main", "hid_app" if mode == "keyboard" else "uart_app"),
                  ("bleController", "bleLl", "bleCrypto", "bleRadio", "blePeripheralNext",
                   "blePeripheralAdvertise", "blePeripheralReceive", "blePeripheralConnect",
                   "bleradioStart", "bleradioStop", "bleradioSynchronize"))
    check_imports(("ble_radio_xhal", "ble_packet_xhal", "ble_peripheral_xhal", "ble_owner_xhal"),
                  ("nus", "uartApp", "sc", "SIOD", "BLERADIOD"))
    require(not ({"nusNext", "nusConnect", "nusComplete"} & symbols.keys()),
            "Directed test peer linked into general BLE peripheral")
    # Inspect all protocol code, including sections discarded from the final ELF.
    modules = ("gatt", "l2cap", "smp", "channels", "gap", "ll", "crypto", "ll_crypto", "controller")
    if mode == "keyboard":
        modules += ("hid_keyboard",)
        require("bleHidInput" in symbols and not any(
            s.startswith(("nus", "uartApp")) for s in symbols), "Unexpected keyboard profile")
    objects = [build / "obj" / ("ble_" + name + ".o") for name in modules]
    with tempfile.TemporaryDirectory() as directory:
        combined = Path(directory) / "protocol.o"
        output("ld", "-r", "-o", combined, *objects)
        imports = {line.split()[-1] for line in output("nm", "-u", combined) if line.strip()}
        extra = imports - {"memcmp", "memcpy", "memset", "memmove", "strlen"}
        require(not extra, "Unexpected portable BLE dependency " + ", ".join(sorted(extra)))
    for api in ("bleGattRegister", "bleGattReceive", "bleL2capReceive", "bleRadioExchange",
                "bleControllerReceive", "bleControllerNext", "blePeripheralRun",
                "bleGapBuild", "bleChannelsReceive", "bleLlConnect", "bleLlNext", "bleLlTrack"):
        require(api in symbols, "Missing BLE host or binding symbol " + api)
image = (build / "radio.bin").read_bytes()
sram_end = 0x20003000 if small else 0x20006800
if mode == "echo":
    require(b"CH592F BASIC echo ch=39 1M FUN1" in image, "Wrong BASIC echo image")
if small:
    require(symbols["__vectors_end__"] == 36 * 4, "Wrong CH572 vector count")
    # li t0,0x2d / csrw 0xbc0,t0 in crt0. Check the reset write without
    # reading the live CSR or changing instruction timing after RF startup.
    start = symbols["_crt0_entry"]
    require(struct.pack("<II", 0x02D00293, 0xBC029073) in image[start:start + 64],
            "CH572 startup must enable ROM_LOOP_ACC and preserve interrupt remapping")
    require("SIOD1" in symbols and "SIOD0" not in symbols, "Wrong CH572 console")
    for func in ("sio_lld_read", "sio_lld_serve_interrupt"):
        require(0x20000000 <= symbols[func] < sram_end, func + " outside SRAM")
    for base, entry in [(0, "__port_irq_entry"), (symbols["_irq_vectors"], "Vector6C")]:
        target, = struct.unpack_from("<I", image, base + 4 * 27)
        require(target == symbols[entry], "IRQ27 does not dispatch to " + entry)
    require(symbols["__heap_end__"] == sram_end, "Wrong CH572 SRAM layout")
    require(symbols["__heap_base__"] <= sram_end, "CH572 SRAM overflow")
    require(any((name == "dispatch_events" or name.startswith("dispatch_events."))
                and 0 < address < len(image) for name, address in symbols.items()),
            "CH572 UART callback dispatch must stay in flash at 60 MHz")
    require(chip.encode() + b" RT/XHAL RADIO" in image, "Wrong target")
    if mode == "keyboard":
        name, product = (b"ChibiOS 570K", 0x0570) if chip == "CH570D" else (b"ChibiOS 572K", 0x0572)
        require(name in image and struct.pack("<BHHH", 1, 0xFFFF, product, 1) in image,
                "Wrong keyboard name or PnP ID")
    else:
        require(b"CH57UART" in image, "Wrong UART profile")
require(len(image) <= (0x38000 if small else 0x6C000), "Image overlaps the UART or keyboard bond area")
if mode in ("secure", "secure-soak", "secure-battery", "keyboard"):
    for api in ("bleCryptoCcm", "bleLlCryptoControl", "bleLlCryptoProtect", "bleLlCryptoOpen",
                "bleSmpReceive", "bleSmpEncrypted", "bleSmpPoll", "bleGapPeer"):
        require(api in symbols, "Missing secure host symbol " + api)
    require("scAes128" in symbols and "scBondOpen" in symbols and "scSeed" in symbols,
            "Missing board security adapters")
    soft = build.name.endswith("-soft")
    if chip == "CH570D":
        require(soft and b"software AES gate=unconfirmed" in image and
                b"hardware AES" not in image, "CH570D software AES status")
    if small:
        gate = b"software AES gate=off" if soft else b"hardware AES gate=on"
        require(gate in image, "CH572 clock configuration does not match the AES backend")
    if soft:
        # The startup copy ends after .ramtext. Check the entire hot path,
        # including local helpers that the compiler may rename.
        lo, hi = symbols["__data_base__"], symbols["__data_end__"]
        require(0x20000000 <= lo < hi <= sram_end and
                symbols["__textdata_base__"] + hi - lo <= len(image),
                "Invalid software AES startup copy")
        for func in ("scAes128", "aes_mul4", "aes_sub_bytes", "aes_transpose"):
            addrs = [v for s, v in symbols.items() if s == func or s.startswith(func + ".")]
            require(addrs and all(lo <= v < hi for v in addrs), func + " outside copied SRAM")
        check_ram_references("aes_soft")
    else:
        require(symbols["scAes128"] < len(image), "Hardware AES adapter outside flash")
    backend = "aes_soft.o" if soft else "aes_ch592.o"
    require({p.name for p in (build / "obj").glob("aes_*.o")} == {backend},
            "Expected exactly one AES object, " + backend)
    # CodeFlash is unavailable while flash_page runs. All direct references
    # must resolve inside this object's SRAM section, even compiler helpers.
    check_ram_references("flash_ch592")
    for name in ("flash_config","flash_wait","flash_begin","flash_end","flash_in","flash_page"):
        require(any((s==name or s.startswith(name+".")) and 0x20000000<=v<sram_end
                    for s,v in symbols.items()), name+" outside SRAM")
require(0x20000000 <= symbols["Vector54"] < sram_end, "LLE ISR outside SRAM")
for base, entry in [(0, "__port_irq_entry"), (symbols["_irq_vectors"], "Vector54")]:
    target, = struct.unpack_from("<I", image, base + 4 * 21)
    require(target == symbols[entry], "IRQ21 does not dispatch to " + entry)

# Clock changes affect flash fetch timing on both targets. The radio driver
# only leaves its SRAM code and state to wake the owner after the operation.
require(0x20000000 <= symbols["switch_clock"] < sram_end, "switch_clock outside SRAM")
check_ram_references("hal_lld")
check_ram_references("hal_ble_radio_lld", ("BLERADIOD1", "__port_isr_locked", "chThdResumeI"))
# The reply callbacks have 25 us on the CH57x and 45 us on the CH592F.
callbacks = ("bleRadioAnswerNone", "bleRadioAnswerScan", "bleRadioAnswerData")
for func in callbacks:
    require(0x20000000 <= symbols.get(func, 0x20000000) < sram_end, func + " outside SRAM")
require(any(func in symbols for func in callbacks), "Missing reply callback")
require(0x20000000 <= symbols["ble_radio_lld_get_time"] < sram_end, "Radio clock outside SRAM")
check_ram_references("ble_radio_xhal", ("ble_radio_lld_get_time",))
if mode in ("bench", "trial"):
    for name in ("answer_peer", "demo_peer"):
        require(0x20000000 <= symbols.get(name, 0) < sram_end, name + " missing or outside SRAM")
    check_ram_references("main", ("bleRadioAnswerNone", "bleRadioAnswerScan", "demo_peer"))

print("PASS IRQ21 dispatch and RAM references,", len(image),
      "bytes image,", symbols["__heap_end__"] - symbols["__heap_base__"],
      "bytes linker heap")
