"""Derive the factory-assembled EVT1 variant from Rev D without editing it."""
import csv
from pathlib import Path

HERE = Path(__file__).resolve().parent


def read(name):
    with (HERE.parent / name).open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def write(name, rows):
    with (HERE / name).open("w", newline="", encoding="utf-8") as f:
        csv.writer(f, lineterminator="\n").writerows(rows)


def design():
    parts = {}
    nets = {r["Net"]: r["Pins"].split() for r in read("netlist.csv")}
    for r in read("bom.csv"):
        for ref in r["Designator"].split():
            if ref != "RT1":  # supplied on the battery harness, not on the PCB
                parts[ref] = (r["Value"], r["Footprint"], r["LCSC"])

    def split(net, pins, new, shunt):
        for pin in pins:
            nets[net].remove(pin)
        nets[net].append(shunt + ".2")
        nets[new] = pins + [shunt + ".1"]
        parts[shunt] = ("100mR", "0805", "C127687")

    parts.update({
        "J3": ("TYPE-C 6P(073)", "TYPE-C-SMD_TYPE-C-6P-073", "C668623"),
        "J4": ("B2B-PH-SM4-TB(LF)(SN)", "JST PH 2.00 vertical", "C160352"),
        "J5": ("FTSH-105-01-L-DV-K-TR", "2x5 1.27mm vertical", "C448647"),
        "J6": ("PZ254-2-07-WS", "2x7 2.54mm right angle", "C5149357"),
        "SW1": ("SK12D07VG4-QCHT", "SPDT SMD", "C49451753"),
    })
    nets["VBUS_5V"].remove("J1.2")
    nets["DOCK_5V"] = ["J1.2", "SW1.3"]
    nets["USB_5V"] = ["J3.A9", "J3.B9", "SW1.1"]
    nets["VBUS_5V"].append("SW1.2")
    nets["GND"] += ["J3.7", "J3.A12", "J3.B12"]
    for n, pin in enumerate(["A5", "B5"], 1):
        ref = f"R_CC{n}"
        parts[ref] = ("5.1k", "0603", "C23186")
        nets[f"CC{n}"] = ["J3." + pin, ref + ".1"]
        nets["GND"].append(ref + ".2")
    for i, net in enumerate(("NTC_SENSE", "GND"), 1):
        nets[net].remove(f"RT1.{i}")
        nets[net].append(f"J4.{i}")

    for i, net in enumerate(("+3V3", "SWDIO_PAD", "GND", "SWCLK_PAD",
                             "GND", None, None, None, "GND", "RST"), 1):
        if net:
            nets[net].append(f"J5.{i}")

    split("BAT_RAW", ["J2.1"], "PACK_P", "R_BAT")
    split("SYS", ["U2.1", "C_U2_SYS.1"], "SYS_OUT", "R_SYS")
    split("+3V3", ["U4.2", "C_U4_OUT1.1", "C_U4_OUT2.1"], "LDO_OUT", "R_3V3")
    # Sense-only pins. A meter or logic analyser must never drive J6.
    for i, net in enumerate(("PACK_P", "BAT_RAW", "SYS_OUT", "SYS", "LDO_OUT",
                             "+3V3", "STAT1", "STAT2", "I2C_SCL", "I2C_SDA",
                             "TEMP_OK", "ALRT"), 1):
        ref = f"R_T{i}"
        parts[ref] = ("1k", "0603", "C21190")
        nets[net].append(ref + ".1")
        nets[f"MON_{i}"] = [ref + ".2", f"J6.{i}"]
    nets["GND"] += ["J6.13", "J6.14"]
    return parts, nets


def physical(pin):
    ref, number = pin.split(".")
    if ref == "J1":
        return "J1" + "ABCD"[int(number)-1] + "-1"
    if number == "EP":
        number = {"U2": "11", "U3": "9"}[ref]
    no = {"G": "1", "S": "2", "D": "3", "K": "1", "A": "2"}.get(number, number)
    return ref + "-" + no


if __name__ == "__main__":
    parts, nets = design()
    pins = [physical(p) for group in nets.values() for p in group]
    assert len(set(pins)) == len(pins)
    assert {p.split(".")[0] for group in nets.values() for p in group} == set(parts)
    assert all(len(group) > 1 for group in nets.values())
    write("parts.csv", [["Designator", "Value", "Footprint", "LCSC"]] +
          [[ref, *data] for ref, data in parts.items()])
    write("nets.csv", [["Net", "Pins"]] + [[n, " ".join(p)] for n, p in nets.items()])
    print(f"{len(parts)} logical items, {len(nets)} nets, {len(pins)} pins")
