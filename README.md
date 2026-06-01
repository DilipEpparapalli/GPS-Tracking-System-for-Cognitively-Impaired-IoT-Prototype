# GPS Tracking System for Cognitively Impaired — IoT Prototype

> **ECE508 IoT Final Project · George Mason University · Spring 2022**  
> Team #6 — Dilip Epparapalli, Venkat Nitin Patnala, Abhilasha Arun Salunke

A compact, end-to-end IoT system that tracks the real-time location of a device using GPS and Wi-Fi, stores coordinates in the cloud, and sends an email alert when the device moves outside a configurable geofence radius.

---

## 📸 Hardware

![Hardware prototype — Arduino Nano 33 IoT + BN-220 GPS on breadboard](docs/hardware_photo.jpeg)

---

# 🗺️ How It Works

```
BN-220 GPS Module
       │  UART (Serial1, 9600 baud)
       ▼
Arduino Nano 33 IoT
  • Parses NMEA sentences via TinyGPS++
  • Serializes lat/lng into JSON (ArduinoJson)
  • HTTP POST → Heroku server every 60 seconds
  • HTTP GET  ← reads back computed result, prints to Serial Monitor
       │  Wi-Fi (NINA module, 2.4 GHz)
       ▼
FastAPI Server (Heroku)
  • /loc POST — receives coordinates, writes to MongoDB, checks geofence
  • /loc GET  — reads latest doc, returns lat, lng, distance, address
       │
       ├──▶ MongoDB Atlas — stores every coordinate update as a document
       └──▶ Mailgun API   — sends email alert if device > 2 miles from reference point
```

The reference point is set to the **ECE Department at George Mason University** (`38.827466, -77.304956`). Any location beyond 2 miles triggers a warning email with the exact address (reverse-geocoded via Geopy/Nominatim).

---

## 📁 Repository Structure

```
.
├── arduino/
│   ├── FinalProject.ino        # Main Arduino sketch
│   ├── modTinyGPSpp.cpp        # Modified TinyGPS++ library source
│   └── modTinyGPSpp.h          # Modified TinyGPS++ library header
│
├── server/
│   ├── main.py                 # FastAPI app — POST and GET /loc endpoints
│   ├── Procfile                # Heroku process declaration (uvicorn)
│   ├── requirements.txt        # Python dependencies
│   └── util/
│       ├── __init__.py         # Exports models
│       └── models.py           # Pydantic request/response models
│
├── fritzing/
│   └── GPSTrackingFinalProject.fzz   # Fritzing wiring diagram (open in Fritzing)
│
├── docs/
│   ├── IoT_Report_Team6.pdf    # Full project paper (IEEE-format)
│   └── hardware_photo.jpeg     # Photo of the assembled prototype
│
└── README.md
```

---

## 🔧 Hardware Components

| Component                 | Details                                                   |
| ------------------------- | --------------------------------------------------------- |
| **Arduino Nano 33 IoT**   | SAMD21G 32-bit @ 48 MHz, U-Blox NINA-W102 Wi-Fi/BT module |
| **Beitian BN-220 GPS**    | U-Blox M8030-KT, NMEA-0183, 9600 baud default, 22×20×6 mm |
| Breadboard + jumper wires | Standard half-size breadboard                             |
| USB cable                 | Powers the Arduino from laptop/USB power bank             |

### Wiring

| BN-220 Pin | Arduino Nano 33 IoT Pin |
| ---------- | ----------------------- |
| VCC        | 3.3V                    |
| GND        | GND                     |
| TX         | RX1 (Serial1 receive)   |
| RX         | TX1 (Serial1 transmit)  |

> Open `fritzing/GPSTrackingFinalProject.fzz` in [Fritzing](https://fritzing.org/) for the full wiring diagram.

---

## 🛠️ Arduino Setup

### Libraries Required
Install these through the Arduino Library Manager (`Sketch → Include Library → Manage Libraries`):

| Library             | Purpose                                |
| ------------------- | -------------------------------------- |
| `WiFiNINA`          | Wi-Fi connectivity via the NINA module |
| `ArduinoHttpClient` | HTTP POST and GET requests             |
| `ArduinoJson` (v6)  | Serialize GPS coordinates into JSON    |

The `modTinyGPSpp` library is included directly in the `arduino/` folder — no separate install needed.

### Configuration

Before uploading, open `arduino/FinalProject.ino` and update these two lines:

```cpp
char ssid[] = "YOUR_WIFI_SSID";     // your Wi-Fi network name
char pass[] = "YOUR_WIFI_PASSWORD"; // your Wi-Fi password
```

Also update `serverAddress` if you deploy your own backend:
```cpp
char serverAddress[] = "your-app-name.herokuapp.com";
```

### Upload

1. Open `arduino/FinalProject.ino` in the Arduino IDE.
2. Select board: **Arduino Nano 33 IoT** (`Tools → Board`).
3. Select the correct COM/serial port.
4. Upload. Open Serial Monitor at **9600 baud** to watch GPS lock and HTTP responses.

> **Note:** The GPS module may take 26–60 seconds to get its first fix (cold start). Keep it near a window or outdoors for best results.

---

## 🐍 Backend Setup

### Local Development

```bash
cd server/
pip install -r requirements.txt
uvicorn main:app --reload
```

The API will be available at `http://localhost:8000`.

### API Endpoints

#### `POST /loc`
Receives GPS coordinates from the Arduino, stores them in MongoDB, and triggers an email alert if the geofence is breached.

**Request body:**
```json
{
  "location": [38.8628860, -77.3270050]
}
```

**Response:**
```json
{ "Success": true }
```

#### `GET /loc`
Returns the most recently stored location with distance from the reference point and a reverse-geocoded address.

**Response:**
```json
{
  "Latitude": 38.8628860,
  "Longitude": -77.3270050,
  "Description": "Your object is roaming beyond the limit at a distance of 2.71 Miles\n and at the Address : ..."
}
```

### Deploying to Heroku

```bash
# From the server/ directory
heroku login
heroku create your-app-name
git push heroku main
```

Heroku uses the `Procfile` to start the server:
```
web: uvicorn main:app --reload --host 0.0.0.0 --port $PORT
```

---

## ⚙️ Configuration

### Geofence Reference Point
Edit `server/main.py` to change the reference location and alert radius:

```python
ref_location = (38.827466, -77.304956)  # ECE Dept, George Mason University
```

The distance threshold (currently 2 miles) is checked in the POST handler:
```python
if dist > 2:   # change this value to adjust the geofence radius
    # sends Mailgun alert email
```

### MongoDB
The project uses a free MongoDB Atlas cluster. To use your own:
1. Create a cluster at [mongodb.com](https://mongodb.com).
2. Replace the connection string in `server/main.py`:
```python
db_url = "mongodb+srv://<user>:<password>@<cluster>.mongodb.net/..."
```

### Mailgun Alerts
Replace the Mailgun credentials and recipient in `server/main.py`:
```python
requests.post(
    "https://api.mailgun.net/v3/<your-sandbox>.mailgun.org/messages",
    auth=("api", "<your-api-key>"),
    data={
        "from": "Location Bot <bot@yourdomain.com>",
        "to": ["your-email@example.com"],
        ...
    }
)
```

---

## 📄 Paper

The full IEEE-format project report is in [`docs/IoT_Report_Team6.pdf`](docs/IoT_Report_Team6.pdf). It covers the motivation, hardware specs, system architecture, challenges faced, and results.

---

## 🚀 Future Improvements

- Google Maps API integration to show real-time location on a map UI
- Path history visualization (track the full route, not just the latest point)
- Mobile app for caregivers instead of email alerts
- Multiple geofence zones with different alert levels
- Battery-powered enclosure for truly portable use
- HTTPS support on the Arduino side (currently HTTP only)

---

## 📚 Key References

- [TinyGPS++ Library](https://github.com/mikalhart/TinyGPS)
- [FastAPI Documentation](https://fastapi.tiangolo.com/)
- [ArduinoJson v6](https://arduinojson.org/v6/doc/)
- [ArduinoHttpClient](https://github.com/arduino-libraries/ArduinoHttpClient)
- [Geopy](https://pypi.org/project/geopy/)
- [Mailgun API](https://documentation.mailgun.com/en/latest/quickstart-sending.html)
- [MongoDB Atlas](https://www.mongodb.com/basics/create-database)

---

## 📝 License

This project was built for academic purposes as part of GMU ECE508 (IoT Systems), Spring 2022.
