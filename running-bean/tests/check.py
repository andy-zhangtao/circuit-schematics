"""Compare Rev D/EVT1 with separate EasyEDA exports; screen circuit behavior."""
import csv
import importlib.util
from itertools import product
import math
from pathlib import Path
import re
import shutil
import struct
import subprocess
import unittest
import xml.etree.ElementTree as ET
import zipfile


HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def rows(name):
    with (ROOT / name).open(encoding="utf-8", newline="") as src:
        return list(csv.DictReader(src))


def physical(pin):
    ref, number = pin.split(".")
    if ref == "J1":
        return "J1" + "ABCD"[int(number) - 1] + "-1"
    if number == "EP":
        number = {"U2": "11", "U3": "9"}[ref]
    number = {"G": "1", "S": "2", "D": "3", "K": "1", "A": "2"}.get(number, number)
    return f"{ref}-{number}"


class RevD(unittest.TestCase):
    def test_connectivity(self):
        parts = {}
        for row in rows("bom.csv"):
            refs = row["Designator"].split()
            self.assertEqual(len(refs), int(row["Qty"]))
            for ref in refs:
                self.assertNotIn(ref, parts)
                parts[ref] = row

        nets = {}
        pins = {}
        for row in rows("netlist.csv"):
            name = row["Net"]
            self.assertNotIn(name, nets)
            nodes = row["Pins"].split()
            self.assertGreaterEqual(len(nodes), 2, name)
            for node in nodes:
                self.assertNotIn(node, pins)
                pins[node] = name
            nets[name] = sorted(map(physical, nodes))
        self.assertEqual(set(parts), {p.split(".")[0] for p in pins})
        self.assertEqual((len(parts), len(nets), len(pins)), (92, 51, 256))
        export = {}
        for line in (HERE / "erc-protel2.txt").read_text().splitlines():
            name, *nodes = line.split()
            self.assertNotIn(name, export)
            export[name] = sorted(nodes)
        self.assertEqual(nets, export)

        # Independent guardrails: changing both CSV and snapshot must not bypass these.
        for ref, value in {"U2": "BQ25185DLHR", "R_ISET": "5.90k", "R_VSET": "24k",
                           "R_TS": "10k", "R_G1": "620R", "D2": "SMAJ12CA",
                           "D5": "BZT52C8V2", "Q2": "AO3401A", "Q3": "AO3401A",
                           "U9": "ETA7014S2G", "C_OVP_IN": "10uF 50V",
                           "C_OVP_OUT": "1uF 50V", "Q4": "BSS138P,215",
                           "R_G3": "1M", "R_G2": "4.7k", "RT1": "103AT-2",
                           "U10": "TLV7042DDFR", "Q5": "BSS138P,215",
                           "R_BIAS": "47k", "R_TOP": "100k", "R_MID": "27k",
                           "R_LOW": "18k", "R_OK": "100k", "R_OFF": "1M",
                           "R_DELAY": "4.7k", "C_OK": "100nF 50V"}.items():
            self.assertEqual(parts[ref]["Value"], value, ref)
        self.assertNotIn("U9.1", pins)  # FB floating selects internal OVP
        self.assertNotIn("OVP_FLAG", nets)
        for net, group in {
            "BAT_RAW": "J2.1 Q2.D Q4.S",
            "BAT_PROT": "Q2.S Q3.S R_G3.1 U2.2 U3.2 U3.3 TP5.1",
            "Q2_GATE": "Q2.G Q3.D R_G2.1 TP8.1",
            "Q3_GATE": "Q3.G Q4.D R_G3.2",
            "SYS": "U2.1 U4.3",
            "VBUS_PROT": "Q1.S U9.2 U9.4 U9.5 C_OVP_IN.1 TP9.1",
            "VBUS_SAFE": "U9.3 C_OVP_OUT.1 U2.10 TP7.1",
            "VBUS_FUSED": "F1.2 D2.1 Q1.D",
            "NTC_SENSE": "RT1.1 R_BIAS.2 U10.3 U10.6 TP4.1",
            "NTC_COLD": "R_TOP.2 R_MID.1 U10.5",
            "NTC_HOT": "R_MID.2 R_LOW.1 U10.2",
            "TEMP_OK": "U10.1 U10.7 R_OK.2 R_DELAY.1",
            "Q5_GATE": "R_DELAY.2 R_OFF.1 C_OK.1 Q5.G",
            "TS_MR": "U2.6 R_TS.1",
            "TS_RETURN": "R_TS.2 Q5.D",
            "+3V3": "TP2.1 U4.2 R_TOP.1 R_BIAS.1 R_OK.1 U10.8 C_U10.1",
            "GND": "U2.EP U2.4 U2.5 U9.6 D2.2 Q4.G R_G2.2 Q5.S R_OFF.2 "
                   "C_OK.2 RT1.2 U10.4 C_U10.2 R_LOW.2",
        }.items():
            for pin in group.split():
                self.assertEqual(pins[pin], net, pin)

    def test_input_screen(self):
        # One SMAJ12CA data-sheet pulse only; not ESD/trace inductance.
        self.assertGreaterEqual(min(36, 30, 50) - 19.9, 10)  # U9, Q1 |VDS|, CIN
        self.assertLess(5.25, 5.8)  # dock high vs minimum OVP
        self.assertLess(6.4 * 101 / (150 * .99 + 101), 3.0)  # ADC, steady only

    def test_temperature_window(self):
        # 103AT table in kΩ. 5.3k is a conservative hot-side test point,
        # not a claimed exact resistance at 45°C. Screen both history states.
        for rt, allowed in [(0, False), (5.3, False), (10, True),
                            (17.96, True), (27.28, False), (1e9, False)]:
            for a, b, c, d, tol, rail in product(*[(.99, 1.01)] * 4, (.97, 1.03), (3.2, 3.4)):
                total = 100*a + 27*b + 18*c
                hot = rail * 18*c / total
                cold = rail * (27*b + 18*c) / total
                sense = rail * rt*tol / (47*d + rt*tol)
                # ±8mV offset plus full 25mV hysteresis as screening allowance.
                margin = min(sense - hot, cold - sense)
                self.assertGreater(margin if allowed else -margin, .033, (rt, rail))
        # With Q5 on, the 10k return is inside both worst-case exit thresholds.
        self.assertGreater(36.5e-6 * 9900, .145)
        self.assertLess(39.5e-6 * (10100 + 100), .7775)

    def test_contact_face(self):
        face = ET.parse(ROOT / "docs/j1-contact-layout.svg")

        def position(c):
            return ((float(c.get("cx")) - 300) / 40, (500 - float(c.get("cy"))) / 40)

        circles = face.findall(".//{*}circle[@class='pad']")
        pads = list(map(position, circles))
        self.assertEqual(pads, [(0, 0), (5, 0), (5, 3.5), (2.5, 6)])
        self.assertTrue(all(float(c.get("r")) == 30 for c in circles))
        a, b = [position(face.find(f".//{{*}}circle[@id='locator-{k}']")) for k in "AB"]
        self.assertEqual((a, b), ((0, 3), (5, 6)))
        ghosts = [(2*a[0]-x, 2*a[1]-y) for x, y in pads]
        self.assertEqual(ghosts, list(map(position, face.findall(".//{*}circle[@class='padrot']"))))
        self.assertGreaterEqual(min(math.dist(g, p) for g in ghosts for p in pads), 2.5)
        gap = min(abs(math.dist(a, pads[1]) - math.dist(a, pads[i])) for i in (0, 3))
        self.assertGreater(gap - 0.75 - 0.50 - 0.25, 0.42)

    def test_reverse_model(self):
        result = subprocess.run(["ngspice", "-b", str(HERE / "reverse.cir")],
                                capture_output=True, text=True, check=True)
        m = {name: float(value) for name, value in
             re.findall(r"^(\w+_(?:avg|peak|min))\s*=\s*(\S+)", result.stdout, re.M)}
        print("ngspice (A; reverse_bat_min in V):", m)
        self.assertLess(abs(m["revc_recovery_avg"]), 1e-6)
        for case in ("revd_recovery_avg", "depleted_hot_avg"):
            self.assertTrue(.009 < m[case] < .011, case)
        self.assertLess(abs(m["isolated_avg"]), 1e-9)
        self.assertGreater(m["reverse_bat_min"], -.1)
        self.assertLess(abs(m["new_reverse_avg"]), 12e-6)
        self.assertLess(abs(m["hot_reverse_avg"]), 12e-6)
        self.assertGreater(m["normal_charge_avg"], 0.040)
        self.assertLess(m["normal_discharge_avg"], -0.004)
        # Report inrush separately: steady-state isolation is not a hot-plug rating.
        self.assertTrue(math.isfinite(m["hot_reverse_peak"]))


class Evt1(unittest.TestCase):
    def load(self):
        parts = {}
        for row in rows("evt1/parts.csv"):
            ref = row["Designator"]
            self.assertNotIn(ref, parts)
            parts[ref] = row
        nets = {}
        pins = {}
        for row in rows("evt1/nets.csv"):
            name = row["Net"]
            self.assertNotIn(name, nets)
            nodes = row["Pins"].split()
            self.assertGreaterEqual(len(nodes), 2, name)
            for node in nodes:
                self.assertNotIn(node, pins)
                pins[node] = name
            nets[name] = nodes
        return parts, nets, pins

    def test_connectivity(self):
        parts, nets, pins = self.load()
        bom_refs = {}
        for row in rows("evt1/bom.csv"):
            refs = row["Designator"].split()
            self.assertEqual(len(refs), int(row["Qty"]))
            self.assertEqual(len(set(refs)), len(refs))
            for ref in refs:
                self.assertNotIn(ref, bom_refs)
                bom_refs[ref] = row
        self.assertEqual(set(bom_refs), set(parts) | {"RT1"})
        self.assertEqual(len(bom_refs), 114)
        self.assertEqual(len(rows("evt1/bom.csv")), 50)
        for ref, part in parts.items():
            row = bom_refs[ref]
            for col in ("Value", "Footprint", "LCSC"):
                self.assertEqual(part[col], row[col], ref)
            expected = "PCB only (no part)" if ref == "J1" or ref.startswith("TP") else "SMT"
            self.assertEqual(row["Assembly"], expected, ref)
        harness = bom_refs["RT1"]
        self.assertEqual(harness["Value"], "103AT-2 harness")
        self.assertEqual(harness["Footprint"], "TH-2 insulated flying leads + JST PH 2.0 2P plug")
        self.assertEqual(harness["LCSC"], "C5346323")
        self.assertEqual(harness["Qty"], "1")
        self.assertEqual(harness["Assembly"], "Harness / off-board (mates J4)")
        for token in ("J4.1", "NTC_SENSE", "J4.2", "GND", "103AT-2", "PHR-2",
                      "SPH-002T-P0.5S", "PH2.0"):
            self.assertIn(token, harness["Notes"])

        self.assertEqual((len(parts), len(nets), len(pins)), (113, 70, 321))
        self.assertEqual(set(parts), {p.split(".")[0] for p in pins})
        export = {}
        for line in (ROOT / "evt1/erc-protel2.txt").read_text().splitlines():
            name, *nodes = line.split()
            self.assertNotIn(name, export)
            export[name] = sorted(nodes)
        self.assertEqual({name: sorted(map(physical, group)) for name, group in nets.items()},
                         export)

        spec = importlib.util.spec_from_file_location("evt1_design", ROOT / "evt1/design.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        generated_parts, generated_nets = module.design()
        self.assertEqual(generated_parts, {
            ref: (row["Value"], row["Footprint"], row["LCSC"]) for ref, row in parts.items()})
        self.assertEqual({name: sorted(group) for name, group in generated_nets.items()},
                         {name: sorted(group) for name, group in nets.items()})

    def test_factory_interfaces(self):
        parts, nets, pins = self.load()
        self.assertNotIn("RT1", parts)
        self.assertFalse(any(pin.startswith("RT1.") for pin in pins))
        for ref, value in {
            "J3": "TYPE-C 6P(073)", "J4": "B2B-PH-SM4-TB(LF)(SN)",
            "J5": "FTSH-105-01-L-DV-K-TR", "J6": "PZ254-2-07-WS",
            "SW1": "SK12D07VG4-QCHT", "R_CC1": "5.1k", "R_CC2": "5.1k",
            "R_BAT": "100mR", "R_SYS": "100mR", "R_3V3": "100mR",
            **{f"R_T{i}": "1k" for i in range(1, 13)},
        }.items():
            self.assertEqual(parts[ref]["Value"], value, ref)

        for net, group in {
            "VBUS_5V": "F1.1 SW1.2",
            "DOCK_5V": "J1.2 SW1.3",
            "USB_5V": "J3.A9 J3.B9 SW1.1",
            "CC1": "J3.A5 R_CC1.1",
            "CC2": "J3.B5 R_CC2.1",
            "NTC_SENSE": "R_BIAS.2 U10.3 U10.6 TP4.1 J4.1",
            "PACK_P": "J2.1 R_BAT.1 R_T1.1",
            "BAT_RAW": "Q2.D Q4.S R_BAT.2 R_T2.1",
            "SYS_OUT": "U2.1 C_U2_SYS.1 R_SYS.1 R_T3.1",
            "SYS": "U4.3 C_U4_IN.1 TP6.1 R_SYS.2 R_T4.1",
            "LDO_OUT": "U4.2 C_U4_OUT1.1 C_U4_OUT2.1 R_3V3.1 R_T5.1",
        }.items():
            self.assertEqual(set(nets[net]), set(group.split()), net)
            for pin in group.split():
                self.assertEqual(pins[pin], net, pin)

        for pin, net in {
            "J4.1": "NTC_SENSE", "J4.2": "GND",
            "J3.A9": "USB_5V", "J3.B9": "USB_5V",
            "J3.A5": "CC1", "J3.B5": "CC2",
            "J3.7": "GND", "J3.A12": "GND", "J3.B12": "GND",
            "J5.1": "+3V3", "J5.2": "SWDIO_PAD", "J5.3": "GND",
            "J5.4": "SWCLK_PAD", "J5.5": "GND", "J5.9": "GND", "J5.10": "RST",
            "SW1.1": "USB_5V", "SW1.2": "VBUS_5V", "SW1.3": "DOCK_5V",
            "J6.13": "GND", "J6.14": "GND", "R_CC1.2": "GND", "R_CC2.2": "GND",
            "U2.EP": "GND", "R_3V3.1": "LDO_OUT", "R_3V3.2": "+3V3",
            "TP2.1": "+3V3", "TP6.1": "SYS", "TP4.1": "NTC_SENSE",
        }.items():
            self.assertEqual(pins[pin], net, pin)
        for pin in (6, 7, 8):
            self.assertNotIn(f"J5.{pin}", pins)
        for pin in ("D3.2", "D4.2", "U1.19", "U1.23", "U5.5", "U6.1", "U7.8",
                    "J5.1", "R_3V3.2", "R_T6.1"):
            self.assertEqual(pins[pin], "+3V3", pin)

        sources = ("PACK_P", "BAT_RAW", "SYS_OUT", "SYS", "LDO_OUT", "+3V3",
                   "STAT1", "STAT2", "I2C_SCL", "I2C_SDA", "TEMP_OK", "ALRT")
        for i, source in enumerate(sources, 1):
            self.assertEqual(set(nets[f"MON_{i}"]), {f"J6.{i}", f"R_T{i}.2"})
            self.assertEqual(pins[f"J6.{i}"], f"MON_{i}")
            self.assertEqual(pins[f"R_T{i}.1"], source)
            self.assertEqual(pins[f"R_T{i}.2"], f"MON_{i}")

    def test_exports(self):
        evt = ROOT / "evt1"
        pdf = evt / "schematic.pdf"
        self.assertTrue(pdf.exists())
        self.assertTrue(pdf.read_bytes().startswith(b"%PDF-"))
        if shutil.which("pdfinfo"):
            info = subprocess.run(["pdfinfo", str(pdf)], capture_output=True,
                                  text=True, check=True).stdout
            self.assertRegex(info, r"(?m)^Pages:\s+6$")
        for i in range(1, 7):
            svg = ET.parse(evt / f"schematic-p{i}.svg").getroot()
            self.assertTrue(svg.tag.endswith("svg"))
            self.assertEqual((svg.get("width"), svg.get("height")), ("1191", "846"))
            png = (evt / f"schematic-p{i}.png").read_bytes()
            self.assertEqual(png[:8], b"\x89PNG\r\n\x1a\n")
            self.assertGreater(int.from_bytes(png[16:20], "big"), 1000)
            self.assertGreater(int.from_bytes(png[20:24], "big"), 1000)

    def test_manufacturing_exports(self):
        mfg = ROOT / "evt1/manufacturing"
        smt = set()
        for row in rows("evt1/bom.csv"):
            if row["Assembly"].strip() == "SMT":
                smt.update(row["Designator"].split())
        self.assertEqual(len(smt), 103)

        def read_native(name):
            text = (mfg / name).read_bytes().decode("utf-16")
            return list(csv.DictReader(text.splitlines(), delimiter="\t"))

        bom = read_native("RunningBean_EVT1_BOM.csv")
        self.assertEqual(len(bom), 47)
        bom_des = set()
        for row in bom:
            bom_des.update(d.strip() for d in row["Designator"].split(",") if d.strip())
        self.assertEqual(bom_des, smt)

        cpl = read_native("RunningBean_EVT1_CPL.csv")
        self.assertEqual(len(cpl), 103)
        self.assertEqual({row["Designator"].strip('"') for row in cpl}, smt)
        self.assertEqual({row["Layer"].strip('"') for row in cpl}, {"T"})

        with (mfg / "RunningBean_EVT1_JLC_BOM.csv").open(encoding="utf-8", newline="") as src:
            jlc_bom = list(csv.DictReader(src))
        self.assertEqual(len(jlc_bom), 47)
        jlc_bom_des = set()
        for row in jlc_bom:
            jlc_bom_des.update(row["Designator"].split())
        self.assertEqual(jlc_bom_des, smt)

        with (mfg / "RunningBean_EVT1_JLC_CPL.csv").open(encoding="utf-8", newline="") as src:
            jlc_cpl = list(csv.DictReader(src))
        self.assertEqual(len(jlc_cpl), 103)
        self.assertEqual({row["Designator"] for row in jlc_cpl}, smt)
        self.assertTrue(all(re.fullmatch(r"\d+(?:\.\d+)?", row["Mid X"]) for row in jlc_cpl))
        self.assertTrue(all(re.fullmatch(r"\d+(?:\.\d+)?", row["Mid Y"]) for row in jlc_cpl))

        with zipfile.ZipFile(mfg / "RunningBean_EVT1_Gerber.zip") as archive:
            names = set(archive.namelist())
            for required in (
                    "Gerber_TopLayer.GTL", "Gerber_BottomLayer.GBL",
                    "Gerber_InnerLayer1.G1", "Gerber_InnerLayer2.G2",
                    "Gerber_TopSilkscreenLayer.GTO", "Gerber_TopPasteMaskLayer.GTP",
                    "Gerber_BoardOutlineLayer.GKO", "Drill_PTH_Through.DRL",
                    "Drill_NPTH_Through.DRL", "Drill_PTH_Through_Via.DRL"):
                self.assertIn(required, names)
            outline = archive.read("Gerber_BoardOutlineLayer.GKO").decode()
            self.assertIn("X9600000Y7600000", outline)
            npth = archive.read("Drill_NPTH_Through.DRL").decode()
            self.assertIn("T01C3.20000", npth)
            self.assertEqual(len(re.findall(r"(?m)^X[0-9.]+Y[0-9.]+$", npth)), 4)

    def test_factory_hex(self):
        data = {}
        upper = 0
        for lineno, line in enumerate(
                (ROOT / "evt1/factory-test/evt1.hex").read_text().splitlines(), 1):
            self.assertTrue(line.startswith(":"), lineno)
            raw = bytes.fromhex(line[1:])
            self.assertEqual(sum(raw) & 0xFF, 0, lineno)
            count, addr, kind = raw[0], (raw[1] << 8) | raw[2], raw[3]
            payload = raw[4:4 + count]
            if kind == 0:
                base = (upper << 16) + addr
                for offset, byte in enumerate(payload):
                    self.assertNotIn(base + offset, data)
                    data[base + offset] = byte
            elif kind == 1:
                break
            else:
                self.fail(f"unexpected HEX record type {kind} at line {lineno}")
        self.assertEqual(set(data), set(range(len(data))))
        self.assertLessEqual(len(data), 4096)
        words = struct.unpack_from("<64I", bytes(data[i] for i in range(256)))
        sp, reset, *handlers = words
        self.assertEqual(sp, 0x20040000)
        for pc in [reset, *handlers]:
            self.assertTrue(pc & 1 and 256 <= (pc & ~1) < len(data), hex(pc))


if __name__ == "__main__":
    unittest.main(verbosity=2)
