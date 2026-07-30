# Smart Autonomous Waste Segregation Bin

An autonomous street-side waste bin that segregates waste into 4 categories at the point of disposal, and alerts the municipal corporation when a bin is full.

## Categories
1. **Paper / Covers** (dry, light)
2. **Glass / Metal** (dry, heavy or metallic)
3. **Sanitary / Diapers** (manual slot, no sensing)
4. **Wet / Food waste**

## How it works
- Item drops into a holding chamber where an IR moisture sensor, inductive proximity sensor, and load cell read it.
- An ESP32 decides the category and moves 2 diverter flaps (gravity-fed, no belts/motors carrying the item).
- Sanitary waste bypasses sensing entirely via a separate manual slot.
- Each bin has an ultrasonic fill-level sensor; when a bin crosses ~80% full, the ESP32 sends an alert (WiFi/GSM) to a dashboard so the corporation only sends trucks where needed.

See `/docs` for full design diagrams and rationale.

## Repo structure
- `firmware/` — ESP32 Arduino code (sensor reading, flap control, fill alerts)
- `hardware/` — Bill of materials, wiring notes, servo/sensor specs
- `ml/` — Optional camera + ML classifier (future phase)
- `dashboard/` — Simple web dashboard to receive fill-level alerts
- `docs/` — Design diagrams and write-up

## Status
🚧 Early prototype phase — single-chute mechanical + sensor testing.

## Bill of materials (approx. per unit)
| Part | Approx. cost (INR) |
|---|---|
| ESP32 dev board | 350–450 |
| IR moisture sensor | 50–150 |
| Inductive proximity sensor | 150–250 |
| Load cell + HX711 amp | 200–300 |
| SG90/MG90 servos (x3) | 300–450 |
| Ultrasonic fill sensors (x4, HC-SR04) | 400–600 |
| Solar panel + 12V battery | 800–1200 |
| HDPE body, liners, hardware | ~1000 |
| **Total (approx.)** | **₹3,250 – 4,400** |

## License
MIT (add your preferred license)
