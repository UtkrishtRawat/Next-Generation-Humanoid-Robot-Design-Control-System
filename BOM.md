# Draft Bill of Materials - Humanoid Robot Design Study

Last Updated: December 2025
Revision: 1.2 (honesty pass: totals reconciled, unverified items flagged)

> **Status: draft estimate, nothing purchased.** Prices are rough web
> estimates from when this was written and several are almost certainly
> too low — harmonic drives at $280 and Maxon EC-90 motors at $120 in
> particular would cost far more from real suppliers. Actuators are not
> yet sized from joint torque calculations, and the ~42 actuators listed
> are not mapped 1:1 to the 41-DOF design target in the README. Treat
> the total as a floor, not a budget.

## Summary

- **Estimated Total Cost**: ~$11,370 USD by line-item sum (component
  cost only; excludes shipping, tax, custom machining, and tools)
- **Assembly Time**: unknown — the 120-180 hours previously stated was
  a guess, and there's no mechanical design to assemble yet
- **Lead Time**: unknown until parts are actually specified

---

## 1. STRUCTURAL COMPONENTS

### Frame & Skeleton Materials

| Part ID | Description | Qty | Unit Cost | Total | Supplier | Lead Time | Notes |
|---------|-------------|-----|-----------|-------|----------|-----------|-------|
| ALU-7075-16 | Aluminum 7075-T73 tube 16×16×1mm, 2m length | 4 | $85 | $340 | McMaster-Carr | 1 week | Backbone spine |
| TI-GR5-PLATE | Titanium Grade 5 plate 10×50×100mm | 2 | $120 | $240 | Online Metals | 2 weeks | Shoulder/hip mounting |
| CFRP-TUBE-12 | Carbon fiber tube 12mm OD, 1mm wall, 2m | 8 | $45 | $360 | Fibrelog | 1 week | Limb segments |
| ALU-6061-SHEET | Aluminum 6061-T6 sheet 3mm × 1m × 2m | 2 | $95 | $190 | Local supplier | Same day | Ribcage structure |
| STEEL-4140 | Steel 4140 heat-treated round 25mm × 500mm | 2 | $55 | $110 | Local metal shop | 3 days | Hip joint support |
| MAG-AZ91 | Magnesium alloy AZ91 cast parts (custom) | 1 set | $280 | $280 | Custom foundry | 3 weeks | Elbow/wrist brackets |

**Subtotal**: $1,520

### Fasteners & Hardware

| Part ID | Description | Qty | Unit Cost | Total | Notes |
|---------|-------------|-----|-----------|-------|-------|
| SCREW-M3-SS | M3×12mm stainless steel socket head cap screw | 500 | $0.05 | $25 | General assembly |
| SCREW-M4-SS | M4×16mm stainless steel socket head cap screw | 300 | $0.08 | $24 | Bearing mounting |
| SCREW-M5-SS | M5×20mm stainless steel socket head cap screw | 200 | $0.12 | $24 | Frame assembly |
| NUT-M3-LOCK | M3 nylon-insert locking nut | 300 | $0.06 | $18 | Vibration damping |
| NUT-M4-LOCK | M4 nylon-insert locking nut | 200 | $0.08 | $16 | Motor mounting |
| SPRING-PIN-3 | Spring tension pin 3mm diameter | 50 | $0.15 | $7.50 | Shaft retention |
| WASHER-M3 | Stainless steel washer M3 | 500 | $0.02 | $10 | Load distribution |
| HEX-SPACER | Aluminum hex spacer M3 × 10mm | 100 | $0.25 | $25 | PCB standoffs |

**Subtotal**: $149.50

---

## 2. BEARINGS & JOINT COMPONENTS

| Part ID | Description | Qty | Unit Cost | Total | Load Rating | Supplier | Notes |
|---------|-------------|-----|-----------|-------|-------------|----------|-------|
| BEARING-6000ZZ | Deep groove ball bearing 10×26×8mm, sealed | 20 | $8 | $160 | 1.5 kN | SKF/FAG | General joints |
| BEARING-6001ZZ | Deep groove ball bearing 12×28×8mm | 10 | $9 | $90 | 1.8 kN | SKF | Rotation joints |
| BEARING-ROLLER-32009 | Tapered roller bearing 45×75×20mm | 6 | $18 | $108 | 45 kN radial | NSK | Hip/knee load |
| BEARING-ROLLER-32008 | Tapered roller bearing 40×68×19mm | 6 | $15 | $90 | 38 kN radial | NSK | Ankle/shoulder |
| BEARING-SPHERICAL-212 | Spherical roller bearing 15×35×11mm | 4 | $25 | $100 | 52 kN radial | FAG | Shoulder joints |
| BEARING-ANGULAR-7008 | Angular contact bearing 40×68×15mm | 8 | $12 | $96 | 28 kN radial | SKF | Precision rotation |
| FLEX-COUPLING-6-8 | Flexible jaw coupling 6-8mm bores | 8 | $22 | $176 | 10 Nm | Ruland | Motor-gearbox |
| BEARING-THRUST-51100 | Thrust bearing 10×24×9mm | 4 | $6 | $24 | 4.5 kN axial | Various | Vertical loads |

**Subtotal**: $844

---

## 3. GEARBOXES & REDUCERS

| Part ID | Description | Qty | Unit Cost | Total | Ratio | Torque Rating | Lead Time | Notes |
|---------|-------------|-----|-----------|-------|-------|----------------|-----------|-------|
| HARMONIC-CSF-14-50 | Harmonic Drive 50:1 flexspline | 6 | $280 | $1,680 | 50:1 | 140 Nm | 2 weeks | Shoulder/hip high-load |
| CYCLOIDAL-NEUGART-20 | Neugart cycloidal 20:1 reducer | 4 | $150 | $600 | 20:1 | 120 Nm | 3 weeks | Elbow/knee joints |
| STRAIN-WAVE-SUMITOMO-30 | Sumitomo strain wave 30:1 | 6 | $180 | $1,080 | 30:1 | 80 Nm | 2 weeks | Wrist/ankle/fingers |
| SPUR-GEAR-SET | Custom spur gear set 20 DP steel | 2 sets | $120 | $240 | 4:1 | 150 Nm | 4 weeks | Back/spine actuation |

**Subtotal**: $3,600

---

## 4. ACTUATORS & MOTORS

### Primary Motors (Main Limbs)

| Part ID | Description | Qty | Power | Voltage | KV | Torque | Supplier | Cost |
|---------|-------------|-----|-------|---------|-----|--------|----------|------|
| BLDC-MAXON-EC90-100 | BLDC motor EC-90 flat 100W | 6 | 100W | 48V | 150 | 0.64 Nm | Maxon | $120 ea / $720 |
| BLDC-FAULHABER-2742 | BLDC coreless 60W | 4 | 60W | 48V | 250 | 0.23 Nm | Faulhaber | $85 ea / $340 |

### Secondary Motors (Hand/Fingers)

| Part ID | Description | Qty | Power | Voltage | Speed | Supplier | Cost |
|---------|-------------|-----|-------|---------|-------|----------|------|
| SERVO-TOWER-MG90S | Metal gear servo ~1.8 kg-cm, 4.8-6V (not 12V) | 20 | 3.6W | 5V | 60 rpm | Tower Pro | $8 ea / $160 |
| SERVO-METAL-18KG | Metal servo 18 kg-cm (voltage/part unverified) | 10 | 6W | 12V | 90 rpm | Various | $12 ea / $120 |

### Linear Actuators

| Part ID | Description | Qty | Force | Voltage | Speed | Supplier | Cost |
|---------|-------------|-----|-------|---------|-------|----------|------|
| LINEAR-LINAK-LA12 | Linear actuator 100N 48V stroke 100mm | 2 | 100N | 48V | 12 mm/s | Linak | $65 ea / $130 |

**Motor Subtotal**: $1,470

---

## 5. ELECTRONICS & CONTROL

### Microcontroller & Processing

| Part ID | Description | Qty | Unit Cost | Total | Supplier | Notes |
|---------|-------------|-----|-----------|-------|----------|-------|
| STM32H745-EVAL | STM32H745 dual-core evaluation kit | 1 | $180 | $180 | ST Microelectronics | Main control unit |
| JETSON-ORIN-NANO | NVIDIA Jetson Orin Nano 8GB developer kit | 1 | $199 | $199 | NVIDIA | Vision & AI processing |
| RASPBERRY-PI-4 | Raspberry Pi 4 Model B 8GB (optional backup) | 1 | $75 | $75 | Foundation | Fallback controller |

### Motor Drivers & Power Electronics

| Part ID | Description | Qty | Unit Cost | Total | Current Rating | Supplier |
|---------|-------------|-----|-----------|-------|--------|----------|
| DRV8353RS | TI 3-phase gate driver IC | 3 | $45 | $135 | 10A phase | TI/Mouser |
| MOSFET-IRF3205 | Power MOSFET N-channel 55V 110A | 24 | $3.50 | $84 | 110A peak | Various |
| MOSFET-DRIVER-IR2104 | IR2104 MOSFET driver IC | 6 | $5 | $30 | Bootstrap compatible | TI |
| L298N-MODULE | L298N dual motor driver module | 10 | $5 | $50 | 2A continuous | eBay/Amazon | Note: L298N drives brushed DC motors, not BLDC/servos — wrong part for the actuators above, needs replacing |
| GATE-DRIVER-TL494 | TL494 PWM controller IC | 2 | $3 | $6 | 100mA output | Various |

### Power Management & Battery

| Part ID | Description | Qty | Capacity | Voltage | Unit Cost | Total | Notes |
|---------|-------------|-----|----------|---------|-----------|-------|-------|
| LIFEPO4-BATTERY | 48V 180Wh LiFePO4 battery pack | 1 | 180 Wh | 48V nominal | $380 | $380 | Undersized for walking — see runtime table in README (30-60 min realistic, not 4-6 h) |
| BMS-16S | 16S LiFePO4 BMS module with balancing | 1 | - | 48V | $95 | $95 | Smart monitoring |
| BUCK-48-24-15A | 48V→24V 15A buck converter | 1 | - | Input 48V | $45 | $45 | Auxiliary power rail |
| BUCK-48-12-20A | 48V→12V 20A buck converter | 1 | - | Input 48V | $55 | $55 | Mid-level sensors |
| BUCK-48-5-10A | 48V→5V 10A buck converter | 1 | - | Input 48V | $40 | $40 | Logic power rail |
| LDO-5-3.3 | LM1117 5V→3.3V linear regulator 2A | 2 | - | 5V input | $5 | $10 | Reference supply |
| CAPACITOR-ELEC-10u | 10µF 63V electrolytic capacitor | 50 | - | - | $0.10 | $5 | Bulk storage |
| CAPACITOR-CERAMIC-100n | 100nF ceramic 0805 capacitor | 200 | - | - | $0.02 | $4 | Decoupling |

### Sensors

| Part ID | Description | Qty | Interface | Unit Cost | Total | Supplier |
|---------|-------------|-----|-----------|-----------|-------|----------|
| ICM-20948 | 9-DOF IMU (gyro, accel, mag) | 2 | I2C | $25 | $50 | InvenSense |
| REALSENSE-D435 | Intel RealSense D435 depth camera | 1 | USB 3.0 | $199 | $199 | Intel |
| LIVOX-MID360 | LIVOX MID360 LIDAR 360° | 1 | USB+Serial | $249 | $249 | Livox |
| FSR-SENSOR-0-100N | Force Sensitive Resistor 0-100N | 10 | Analog | $3 | $30 | Sparkfun |
| PRESSURE-SENSOR-BMP280 | BMP280 pressure & temperature sensor | 2 | I2C | $8 | $16 | Bosch |
| THERMISTOR-NTC-10K | NTC thermistor 10kΩ @ 25°C | 6 | Analog | $0.50 | $3 | Various |
| ENCODER-12BIT-ABS | 12-bit absolute rotary encoder | 6 | SSI/CANopen | $35 | $210 | Dynapar |
| MICROPHONE-PDM | PDM stereo microphone module | 1 | I2S digital | $15 | $15 | Various |

### Communication Modules

| Part ID | Description | Qty | Standard | Unit Cost | Total | Supplier |
|---------|-------------|-----|----------|-----------|-------|----------|
| ESP32-S3 | ESP32-S3 module (WiFi 4 / 802.11n, not WiFi 6) | 1 | 802.11n | $15 | $15 | Espressif |
| CAN-TRANSCEIVER-TJA1050 | TJA1050 CAN transceiver IC | 2 | CAN 2.0B | $3 | $6 | TI/NXP |
| HC-05 | HC-05 Bluetooth module (optional) | 1 | Bluetooth 4.0 | $8 | $8 | Various |
| USB-HUB-3.0 | USB 3.0 hub internal mount | 1 | USB 3.0 | $20 | $20 | Various |

**Electronics Subtotal**: $2,214

---

## 6. PCB & CIRCUIT BOARD ASSEMBLY

| Part ID | Description | Qty | Unit Cost | Total | Lead Time | Notes |
|---------|-------------|-----|-----------|-------|-----------|-------|
| PCB-MAIN-4LAYER | Custom 4-layer main PCB (10×15cm) | 5 | $65 | $325 | 1 week | Panelized design |
| PCB-MOTOR-4LAYER | 4-layer motor driver PCB (8×12cm) | 5 | $45 | $225 | 1 week | H-bridge layout |
| SOLDER-PASTE-SAC305 | Lead-free solder paste 500g | 1 | $15 | $15 | Same day | RoHS compliant |
| SOLDER-WIRE-1MM | Lead-free solder wire 1mm 250g | 2 | $8 | $16 | Same day | Hand soldering |
| PCB-ASSEMBLY-SERVICE | Professional PCBA assembly & reflow | 1 | $280 | $280 | 2 weeks | Full service JLCPCB |

**PCB Subtotal**: $861

---

## 7. CABLES, CONNECTORS & WIRING

| Part ID | Description | Qty | Unit Cost | Total | Supplier | Notes |
|---------|-------------|-----|-----------|-------|----------|-------|
| CONNECTOR-XT90S | XT90-S anti-spark connector pair | 2 | $8 | $16 | Various | Battery main power |
| CONNECTOR-MOLEX-3.0 | Molex micro-fit 3.0mm headers | 50 | $0.30 | $15 | Molex | Motor/sensor jacks |
| CONNECTOR-JST-PH | JST PH 2.0mm 4-pin headers | 30 | $0.25 | $7.50 | JST | Sensor connectors |
| WIRE-AWG10-SILICONE | 10 AWG silicone wire red+black 10m | 2 | $25 | $50 | Various | Main power distribution |
| WIRE-AWG16-TWISTED | 16 AWG twisted pair shielded 20m | 2 | $12 | $24 | Various | Motor power leads |
| WIRE-AWG22-SHIELDED | 22 AWG shielded cable 50m | 1 | $18 | $18 | Various | Signal lines |
| HEAT-SHRINK-KIT | Heat shrink assortment pack | 1 | $10 | $10 | Various | Insulation |
| USB-CABLE-3.0 | USB 3.0 Type-A to Type-B cable | 3 | $8 | $24 | Various | Sensor connections |
| CAN-TWISTED-PAIR | CAN bus twisted pair 50m | 1 | $20 | $20 | Various | Distributed control |

**Wiring Subtotal**: $184.50

---

## 8. THERMAL MANAGEMENT

| Part ID | Description | Qty | Dimensions | Unit Cost | Total | Supplier |
|---------|-------------|-----|-----------|-----------|-------|----------|
| HEATSINK-ALUMINUM-50MM | Aluminum heatsink profile 50×50×30mm | 4 | 50×50×30mm | $12 | $48 | Various |
| THERMAL-PAD-INTERFACE | Thermal interface material pad 1mm | 10 | 100×100mm | $2 | $20 | Various |
| FAN-48V-DC-50MM | 50mm 48V DC cooling fan (dual ball) | 4 | 50×50×15mm | $15 | $60 | Ebm-papst |
| FAN-CONTROLLER-PWM | PWM fan speed controller module | 1 | - | $25 | $25 | Various |
| THERMAL-PASTE-COMPOUND | Thermal compound syringe 1g | 1 | - | $5 | $5 | Various |

**Thermal Subtotal**: $158

---

## 9. MECHANICAL ASSEMBLY HARDWARE

### Protective & Structural

| Part ID | Description | Qty | Unit Cost | Total | Notes |
|---------|-------------|-----|-----------|-------|-------|
| RUBBER-BUSHING-KIT | Elastomer isolation bushings assorted | 30 | $3 | $90 | Vibration damping |
| SILICONE-RUBBER-SHEET | Silicone rubber sheet 5mm × 1×2m | 1 | $120 | $120 | Soft padding/skin |
| NEOPRENE-CLOSED-CELL | Closed-cell neoprene 10mm × 1×2m | 1 | $85 | $85 | Shock absorption |
| CABLE-SLEEVE-BRAIDED | Braided polyester cable sleeve 10mm | 2 | $25 | $50 | Wire protection |
| ADHESIVE-EPOXY-STRUCTURAL | Structural epoxy adhesive 2-part | 2 | $12 | $24 | Component bonding |

**Assembly Subtotal**: $369

---

## 10. TOOLS & CALIBRATION EQUIPMENT (Not included in BOM cost)

*These are one-time tool investments, not per-unit costs:*

- Digital multimeter (±0.5% accuracy): $45
- Oscilloscope (100 MHz min): $300-500
- USB UART programmer (STLink): $25
- Brushless motor controller tester: $80
- IMU calibration rig: DIY (~$30 materials)
- CAN bus analyzer: $150-300
- Thermal camera (optional, for troubleshooting): $200-400

---

## COST SUMMARY BY CATEGORY

| Category | Subtotal | Share |
|----------|----------|-------|
| Structural (metals, fasteners) | $1,669.50 | 15% |
| Bearings & joints | $844 | 7% |
| Gearboxes & reducers | $3,600 | 32% |
| Motors & actuators | $1,470 | 13% |
| Electronics & control | $2,214 | 19% |
| PCB & assembly | $861 | 8% |
| Cables & connectors | $184.50 | 2% |
| Thermal management | $158 | 1% |
| Assembly hardware | $369 | 3% |
| **TOTAL** | **~$11,370** | **100%** |

(Shares rounded. An earlier version of this table had an electronics
subtotal that didn't match its line items and percentages that didn't
match the subtotals.)

---

## NOTES & PURCHASING TIPS

1. **Bulk Discounts**: Order fasteners in bulk from industrial suppliers for 15-25% savings
2. **Lead Time Planning**: Gearboxes have longest lead times (2-4 weeks) - order first
3. **Supplier Alternatives**: 
   - Motors: Maxon, Faulhaber, or budget options from AliExpress (longer lead)
   - Bearings: SKF, FAG, NSK all equivalent quality
   - PCB: JLCPCB, PCBway, or local services offer similar pricing

4. **Cost Reduction Options**:
   - Use aluminum 6061 instead of titanium (saves ~$200)
   - Standard servo motors instead of high-performance (saves ~$500)
   - Reduce sensor redundancy (saves ~$150)
   - Single core MCU instead of dual-core (saves ~$80)

5. **Warranty**: Most components include 1-year manufacturer warranty if purchased from authorized suppliers

---

**BOM Version**: 1.2
**Last Updated**: December 2025
**Prepared By**: Utkrisht Rawat (student design study — not a
procurement-ready document)
