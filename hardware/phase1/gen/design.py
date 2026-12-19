"""Phase-1 carrier board: single source of truth for schematic and PCB.

Circuit: docs/hw/phase1_circuit.md. IC pinouts were checked against the manufacturers' datasheets
(TI SLVSCJ8B, SBVS338H, SLLSEY3E, SLLSES0K, SNOSAW6E, SBOS392I, OPA333, SBAS501D; Semtech SM712;
Sensirion SHT4x V7.3; RECOM RSOK-Z Rev.3-2026) and NUCLEO-G031K8 headers against UM2591 Rev 2 Table 9.
"""

TITLE = "pH Sensor Phase-1 Carrier (NUCLEO-G031K8)"
REV = "0.1"
DATE = "2026-12-19"

# ---- footprints ---------------------------------------------------------------
R0603 = "Resistor_SMD:R_0603_1608Metric"
R0805 = "Resistor_SMD:R_0805_2012Metric"
C0603 = "Capacitor_SMD:C_0603_1608Metric"
C0805 = "Capacitor_SMD:C_0805_2012Metric"
C1206 = "Capacitor_SMD:C_1206_3216Metric"
C1210 = "Capacitor_SMD:C_1210_3225Metric"
SOT235 = "Package_TO_SOT_SMD:SOT-23-5"
SOT23 = "Package_TO_SOT_SMD:SOT-23"
SOIC8 = "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm"
SOIC16W = "Package_SO:SOIC-16W_7.5x10.3mm_P1.27mm"
TSSOP16 = "Package_SO:TSSOP-16_4.4x5mm_P0.65mm"
TB4 = "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-4-5.08_1x04_P5.08mm_Horizontal"
TB2 = "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-2-3.5-H_1x02_P3.50mm_Horizontal"
SOCK15 = "Connector_PinSocket_2.54mm:PinSocket_1x15_P2.54mm_Vertical"
HDR2 = "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical"
HDR4 = "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical"
BNC = "Connector_Coaxial:BNC_TEConnectivity_1478204_Vertical"
HOLE = "MountingHole:MountingHole_3.2mm_M3"

# ---- custom symbols (pin: number, name, electrical type) ----------------------
# types: input output bidirectional passive power_in power_out no_connect
SYMBOLS = {
    "TPS7B6933": dict(desc="40 V LDO 3.3 V, SOT-23-5 (DBV). No EN on DBV.",
                      left=[("1", "IN", "power_in"), ("2", "NC", "no_connect")],
                      right=[("5", "OUT", "passive")],
                      bottom=[("3", "GND", "power_in"), ("4", "GND", "passive")]),
    "TPS7A2033": dict(desc="Low-noise LDO 3.3 V, SOT-23-5 (DBV)",
                      left=[("1", "IN", "power_in"), ("3", "EN", "input")],
                      right=[("5", "OUT", "passive"), ("4", "NC", "no_connect")],
                      bottom=[("2", "GND", "power_in")]),
    "RSOK-2405SZ": dict(desc="RECOM isolated DC-DC 9-36 V -> 5 V 1 W, 3 kVDC, SIP8 (pin 4 absent)",
                        left=[("2", "+Vin", "power_in"), ("3", "CTRL", "input"), ("1", "-Vin", "power_in")],
                        right=[("6", "+Vout", "passive"), ("5", "NC", "no_connect"), ("8", "NC", "no_connect"),
                               ("7", "-Vout", "passive")]),
    "THVD1410": dict(desc="3.3 V RS-485 transceiver, SOIC-8",
                     left=[("4", "D", "input"), ("3", "DE", "input"), ("2", "~{RE}", "input"), ("1", "R", "output")],
                     right=[("6", "A", "bidirectional"), ("7", "B", "bidirectional")],
                     top=[("8", "VCC", "power_in")], bottom=[("5", "GND", "power_in")]),
    "ISO7731F": dict(desc="Triple digital isolator 2 fwd / 1 rev, default low, SOIC-16W. Side 1 = MCU (floating), side 2 = cable",
                     left=[("1", "VCC1", "power_in"), ("7", "EN1", "input"), ("3", "INA", "input"),
                           ("4", "INB", "input"), ("5", "OUTC", "output"), ("6", "NC", "no_connect"),
                           ("2", "GND1", "power_in"), ("8", "GND1", "passive")],
                     right=[("16", "VCC2", "power_in"), ("10", "EN2", "input"), ("14", "OUTA", "output"),
                            ("13", "OUTB", "output"), ("12", "INC", "input"), ("11", "NC", "no_connect"),
                            ("15", "GND2", "power_in"), ("9", "GND2", "passive")]),
    "LMP7721": dict(desc="3 fA electrometer op-amp, SOIC-8. Pins 2/7 = guard (datasheet)",
                    left=[("1", "+IN", "input"), ("8", "-IN", "input"), ("2", "GRD", "passive"), ("7", "GRD", "passive")],
                    right=[("4", "OUT", "output"), ("5", "NC", "no_connect")],
                    top=[("6", "V+", "power_in")], bottom=[("3", "V-", "power_in")]),
    "OPA333": dict(desc="Zero-drift op-amp, SOT-23-5 (DBV)",
                   left=[("3", "+IN", "input"), ("4", "-IN", "input")],
                   right=[("1", "OUT", "output")],
                   top=[("5", "V+", "power_in")], bottom=[("2", "V-", "power_in")]),
    "REF3312": dict(desc="1.25 V reference, SOT-23-3 (DBZ)",
                    left=[("1", "IN", "power_in")], right=[("2", "OUT", "output")],
                    bottom=[("3", "GND", "power_in")]),
    "ADS1220": dict(desc="24-bit delta-sigma ADC, TSSOP-16 (PW)",
                    left=[("11", "AIN0/REFP1", "input"), ("10", "AIN1", "input"), ("7", "AIN2", "input"),
                          ("6", "AIN3/REFN1", "bidirectional"), ("9", "REFP0", "input"), ("8", "REFN0", "input")],
                    right=[("1", "SCLK", "input"), ("2", "~{CS}", "input"), ("16", "DIN", "input"),
                           ("15", "DOUT/~{DRDY}", "output"), ("14", "~{DRDY}", "output"), ("3", "CLK", "input")],
                    top=[("12", "AVDD", "power_in"), ("13", "DVDD", "power_in")],
                    bottom=[("5", "AVSS", "power_in"), ("4", "DGND", "power_in")]),
    "SM712": dict(desc="Asymmetric RS-485 TVS -7/+12 V, SOT-23",
                  left=[("1", "IO1", "passive"), ("2", "IO2", "passive")], bottom=[("3", "GND", "passive")]),
    "SHT40": dict(desc="Humidity/temperature sensor, DFN-4. Centre pad NOT connected (no copper)",
                  left=[("1", "SDA", "bidirectional"), ("2", "SCL", "input")],
                  top=[("3", "VDD", "power_in")], bottom=[("4", "VSS", "power_in")]),
}

# ---- parts --------------------------------------------------------------------
# (ref, symbol, value, footprint, {pin: net}, block, extra props)
# symbol: "Lib:Name" from KiCad stock libs, or "phase1:Name" from SYMBOLS above.
P = []


def part(ref, sym, value, fp, pins, block, **props):
    P.append(dict(ref=ref, sym=sym, value=value, fp=fp, pins=pins, block=block, props=props))


def R(ref, value, a, b, block, fp=R0603, **kw):
    part(ref, "Device:R", value, fp, {"1": a, "2": b}, block, **kw)


def C(ref, value, a, b, block, fp=C0603, **kw):
    part(ref, "Device:C", value, fp, {"1": a, "2": b}, block, **kw)


# 1. Power input & protection — cable side (ground GNDC)
B = "1 Power input / protection (cable side)"
part("J1", "Connector_Generic:Conn_01x04", "V+ V- A B", TB4,
     {"1": "VIN_RAW", "2": "GNDC", "3": "BUS_A", "4": "BUS_B"}, B, MPN="Phoenix MKDS 1,5/4-5,08")
part("F1", "Device:Polyfuse", "PTC 60V 200mA", "Fuse:Fuse_1812_4532Metric", {"1": "VIN_RAW", "2": "VIN_F"}, B,
     MPN="TBD 60 V 1812 PTC")
part("D1", "Device:D_Schottky", "SS16", "Diode_SMD:D_SMA", {"1": "VIN_P", "2": "VIN_F"}, B, MPN="SS16")
part("D2", "Device:D_Zener", "SMBJ33A", "Diode_SMD:D_SMB", {"1": "VIN_P", "2": "GNDC"}, B, MPN="SMBJ33A-13-F")
C("C1", "10uF 50V", "VIN_P", "GNDC", B, fp=C1210)
C("C2", "100nF 50V", "VIN_P", "GNDC", B)
part("U1", "phase1:TPS7B6933", "TPS7B6933QDBVRQ1", SOT235,
     {"1": "VIN_P", "2": None, "3": "GNDC", "4": "GNDC", "5": "3V3_C"}, B, MPN="TPS7B6933QDBVRQ1")
C("C3", "4.7uF 10V", "3V3_C", "GNDC", B, fp=C0805)
part("PS1", "phase1:RSOK-2405SZ", "RSOK-2405SZ/H3", "phase1:RECOM_RSOK_SIP8",
     {"1": "GNDC", "2": "VIN_P", "3": None, "5": None, "6": "5V_ISO", "7": "GND", "8": None}, B,
     MPN="RECOM RSOK-2405SZ/H3")
C("C4", "2.2uF 50V", "VIN_P", "GNDC", B, fp=C1206)

# 2. RS-485 — cable side
B = "2 RS-485 (cable side)"
part("U2", "phase1:THVD1410", "THVD1410DR", SOIC8,
     {"1": "RO_C", "2": "DE_C", "3": "DE_C", "4": "TXD_C", "5": "GNDC", "6": "BUS_A", "7": "BUS_B", "8": "3V3_C"}, B,
     MPN="THVD1410DR")
C("C5", "100nF", "3V3_C", "GNDC", B)
R("R1", "10k", "RO_C", "3V3_C", B)
R("R2", "10k", "DE_C", "GNDC", B)
part("D3", "phase1:SM712", "SM712", SOT23, {"1": "BUS_A", "2": "BUS_B", "3": "GNDC"}, B, MPN="SM712.TCT")
R("R3", "120R", "BUS_A", "TERM", B, fp=R0805)
part("JP1", "Jumper:Jumper_2_Open", "TERM 120R", HDR2, {"1": "TERM", "2": "BUS_B"}, B)

# 3. Isolator
B = "3 Digital isolator"
part("U3", "phase1:ISO7731F", "ISO7731FDWR", SOIC16W,
     {"1": "3V3_D", "2": "GND", "3": "MCU_TX", "4": "MCU_DE", "5": "MCU_RX", "6": None, "7": "3V3_D", "8": "GND",
      "9": "GNDC", "10": "3V3_C", "11": None, "12": "RO_C", "13": "DE_C", "14": "TXD_C", "15": "GNDC",
      "16": "3V3_C"}, B, MPN="ISO7731FDWR")
C("C6", "100nF", "3V3_D", "GND", B)
C("C7", "100nF", "3V3_C", "GNDC", B)

# 4. Floating power
B = "4 Floating power"
C("C8", "10uF 10V", "5V_ISO", "GND", B, fp=C0805)
C("C9", "100nF", "5V_ISO", "GND", B)
part("U4", "phase1:TPS7A2033", "TPS7A2033PDBVR", SOT235,
     {"1": "5V_ISO", "2": "GND", "3": "5V_ISO", "4": None, "5": "3V3_AR"}, B, MPN="TPS7A2033PDBVR")
C("C10", "1uF", "5V_ISO", "GND", B)
C("C11", "2.2uF", "3V3_AR", "GND", B, fp=C0805)
part("FB1", "Device:FerriteBead", "600R@100MHz", "Inductor_SMD:L_0603_1608Metric", {"1": "3V3_AR", "2": "3V3_A"}, B)
C("C12", "10uF 10V", "3V3_A", "GND", B, fp=C0805)
C("C13", "100nF", "3V3_A", "GND", B)

# 5. MCU: NUCLEO-G031K8 sockets (UM2591 Table 9)
B = "5 MCU NUCLEO-G031K8"
cn3 = {"1": None, "2": None, "3": None, "4": "GND", "5": None, "6": None, "7": "MCU_RX", "8": "MCU_TX",
       "9": None, "10": None, "11": "I2C_SCL", "12": "ADC_DRDY", "13": "I2C_SDA", "14": None, "15": None}
cn4 = {"1": None, "2": "GND", "3": None, "4": "5V_ISO", "5": "SPI_MOSI", "6": "SPI_MISO", "7": None, "8": "MCU_DE",
       "9": "SPI_SCK", "10": "ADC_CS", "11": "EXP_PA1", "12": "EXP_PA0", "13": None, "14": "3V3_D", "15": None}
part("J3", "Connector_Generic:Conn_01x15", "NUCLEO CN3", SOCK15, cn3, B,
     Note="CN3: 4 GND, 7 PA10 RX, 8 PA9 TX, 11 PB8 SCL, 12 PA8 DRDY, 13 PB9 SDA")
part("J4", "Connector_Generic:Conn_01x15", "NUCLEO CN4", SOCK15, cn4, B,
     Note="CN4: 2 GND, 4 +5V in, 5 PA7 MOSI, 6 PA6 MISO, 8 PA12 DE, 9 PA5 SCK, 10 PA4 CS, 11 PA1, 12 PA0, 14 +3V3 out")
R("R4", "10k", "MCU_DE", "GND", B)
part("J7", "Connector_Generic:Conn_01x04", "EXP", HDR4, {"1": "3V3_D", "2": "EXP_PA0", "3": "EXP_PA1", "4": "GND"}, B)

# 6. pH front-end
B = "6 pH front-end"
part("J2", "Connector_Generic:Conn_01x02", "pH BNC", BNC, {"1": "GLASS", "2": "VBIAS"}, B,
     Note="BNC centre = glass, shell = reference (VBIAS, NOT ground)")
R("R5", "1M", "GLASS", "GLASS_IN", B, fp=R0805)
part("U5", "phase1:LMP7721", "LMP7721MA", SOIC8,
     {"1": "GLASS_IN", "2": "GUARD", "3": "GND", "4": "GUARD", "5": None, "6": "3V3_A", "7": "GUARD", "8": "GUARD"}, B,
     MPN="LMP7721MA/NOPB")
C("C14", "100nF", "3V3_A", "GND", B)
R("R6", "1k", "GUARD", "AIN0_F", B)
R("R7", "1k", "VBIAS", "AIN1_F", B)
C("C15", "10nF C0G", "AIN0_F", "AIN1_F", B)
C("C16", "1nF C0G", "AIN0_F", "GND", B)
C("C17", "1nF C0G", "AIN1_F", "GND", B)
part("U6", "phase1:REF3312", "REF3312AIDBZR", SOT23, {"1": "3V3_A", "2": "VREF", "3": "GND"}, B, MPN="REF3312AIDBZR")
C("C18", "1uF", "3V3_A", "GND", B)
C("C19", "1uF", "VREF", "GND", B)
part("U7", "phase1:OPA333", "OPA333AIDBVR", SOT235,
     {"1": "VBIAS_OP", "2": "GND", "3": "VREF", "4": "VBIAS_OP", "5": "3V3_A"}, B, MPN="OPA333AIDBVR")
C("C20", "100nF", "3V3_A", "GND", B)
R("R8", "49.9R", "VBIAS_OP", "VBIAS", B)
C("C21", "1uF", "VBIAS", "GND", B)
R("R9", "0R DNP", "VBIAS", "SOLGND", B, DNP="yes")
part("J5", "Connector_Generic:Conn_01x02", "SOL GND (DNP)", TB2, {"1": "SOLGND", "2": None}, B, DNP="yes",
     Note="Phase 2 solution-ground pin")

# 7. ADC + RTD
B = "7 ADC / RTD"
part("U8", "phase1:ADS1220", "ADS1220IPWR", TSSOP16,
     {"1": "SPI_SCK", "2": "ADC_CS", "3": "GND", "4": "GND", "5": "GND", "6": "RTD_HI", "7": "RTD_LO",
      "8": "REFN", "9": "RTD_LO", "10": "AIN1_F", "11": "AIN0_F", "12": "3V3_A", "13": "3V3_D", "14": "ADC_DRDY",
      "15": "SPI_MISO", "16": "SPI_MOSI"}, B, MPN="ADS1220IPWR")
C("C22", "100nF", "3V3_A", "GND", B)
C("C23", "100nF", "3V3_D", "GND", B)
R("R10", "3.24k 0.1%", "RTD_LO", "REFN", B, fp=R0805, MPN="3.24k 0.1% 10ppm thin film")
R("R11", "0R", "REFN", "GND", B, Note="Kelvin tie of REFN0 at Rref ground end")
part("J6", "Connector_Generic:Conn_01x02", "PT1000", TB2, {"1": "RTD_HI", "2": "RTD_LO"}, B)
C("C24", "10nF C0G", "RTD_HI", "RTD_LO", B)

# 8. Housing sensor + I2C expansion
B = "8 Housing humidity / I2C"
part("U9", "phase1:SHT40", "SHT40-AD1B", "Sensor_Humidity:Sensirion_DFN-4_1.5x1.5mm_P0.8mm_SHT4x_NoCentralPad",
     {"1": "I2C_SDA", "2": "I2C_SCL", "3": "3V3_D", "4": "GND"}, B, MPN="SHT40-AD1B-R2")
C("C25", "100nF", "3V3_D", "GND", B)
R("R12", "4.7k", "I2C_SCL", "3V3_D", B)
R("R13", "4.7k", "I2C_SDA", "3V3_D", B)
part("J8", "Connector_Generic:Conn_01x04", "I2C EXP", HDR4,
     {"1": "3V3_D", "2": "GND", "3": "I2C_SCL", "4": "I2C_SDA"}, B, Note="Phase 3: FDC1004 level sensor")

# 9. Mechanical
B = "9 Mechanical"
for i in range(1, 5):
    part("H%d" % i, "Mechanical:MountingHole", "M3", HOLE, {}, B)

# Power nets that need a PWR_FLAG (driven through passives / connectors)
POWER_FLAGS = ["VIN_P", "GNDC", "3V3_C", "5V_ISO", "GND", "3V3_AR", "3V3_A", "3V3_D"]

# Net classes for the PCB
POWER_NETS = {"VIN_RAW", "VIN_F", "VIN_P", "GNDC", "3V3_C", "5V_ISO", "GND", "3V3_AR", "3V3_A", "3V3_D"}
CABLE_NETS = {"VIN_RAW", "VIN_F", "VIN_P", "GNDC", "3V3_C", "BUS_A", "BUS_B", "TERM", "RO_C", "DE_C", "TXD_C"}


def nets():
    out = {}
    for p in P:
        for pin, n in p["pins"].items():
            if n:
                out.setdefault(n, []).append((p["ref"], pin))
    return out


if __name__ == "__main__":
    ns = nets()
    for n in sorted(ns):
        print("%-10s %s" % (n, " ".join("%s.%s" % x for x in ns[n])))
    single = [n for n, v in ns.items() if len(v) < 2]
    print("parts:", len(P), "nets:", len(ns), "single-pin nets:", single)
