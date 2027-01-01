"""Compare the Rev C design with a *separate* EasyEDA export and run ngspice."""
import csv
import math
from pathlib import Path
import re
import subprocess
import unittest
import xml.etree.ElementTree as ET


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


class RevC(unittest.TestCase):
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
        self.assertEqual((len(parts), len(nets), len(pins)), (80, 45, 224))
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
                           "R_RAW": "470k", "R_G2": "100k"}.items():
            self.assertEqual(parts[ref]["Value"], value, ref)
        for net, group in {
            "BAT_RAW": "J2.1 Q2.D Q3.G",
            "BAT_PROT": "Q2.S Q3.S U2.2 U3.3",
            "Q2_GATE": "Q2.G Q3.D R_G2.1",
            "SYS": "U2.1 U4.3",
            "VBUS_SAFE": "U9.5 U2.10",
            "VBUS_FUSED": "F1.2 D2.1 Q1.D",
            "+3V3": "R_FLAG.1 TP2.1 U4.2",
            "GND": "U2.EP U2.4 U2.5 D2.2 R_G2.2 R_RAW.2",
        }.items():
            for pin in group.split():
                self.assertEqual(pins[pin], net, pin)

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
             re.findall(r"^(\w+_(?:avg|peak))\s*=\s*(\S+)", result.stdout, re.M)}
        print("ngspice (A):", m)
        self.assertGreater(m["old_reverse_avg"], 0.040)
        self.assertLess(abs(m["new_reverse_avg"]), 12e-6)
        self.assertLess(abs(m["hot_reverse_avg"]), 12e-6)
        self.assertGreater(m["normal_charge_avg"], 0.040)
        self.assertLess(m["normal_discharge_avg"], -0.004)
        # Report inrush separately: steady-state isolation is not a hot-plug rating.
        self.assertTrue(math.isfinite(m["hot_reverse_peak"]))


if __name__ == "__main__":
    unittest.main(verbosity=2)
