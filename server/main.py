import os
from fastapi import FastAPI, HTTPException
from motor.motor_asyncio import AsyncIOMotorClient
from fastapi.encoders import jsonable_encoder
from fastapi.responses import JSONResponse
from geopy.distance import geodesic
from geopy.geocoders import Nominatim
import requests

from util import GPSSensor

# ---------------------------------------------------------------------------
# Configuration — set these as environment variables (or a .env file locally)
# ---------------------------------------------------------------------------
DB_URL          = os.environ.get("MONGODB_URL", "")
MAILGUN_DOMAIN  = os.environ.get("MAILGUN_DOMAIN", "")
MAILGUN_API_KEY = os.environ.get("MAILGUN_API_KEY", "")
ALERT_EMAIL     = os.environ.get("ALERT_EMAIL", "")

# Reference location: ECE Dept, George Mason University, Fairfax VA
REF_LOCATION    = (38.827466, -77.304956)
GEOFENCE_MILES  = 2.0

# ---------------------------------------------------------------------------
geolocator = Nominatim(user_agent="gps-tracking-iot")


class MongoClient:
    def __init__(self, url: str):
        self.DataBaseClient = None
        self.DB_URL = url

    async def get_db(self):
        return self.DataBaseClient.projectdb

    async def connect_db(self):
        self.DataBaseClient = AsyncIOMotorClient(self.DB_URL)

    async def close_mongo_connection(self):
        self.DataBaseClient.close()


app = FastAPI(title="GPS Tracking API")
MDBClient = MongoClient(DB_URL)
app.add_event_handler("startup", MDBClient.connect_db)


@app.post("/loc")
async def sensor_post(data: GPSSensor):
    """Receive GPS coordinates from the Arduino, store in DB, check geofence."""
    _db = await MDBClient.get_db()
    _sensor = _db["project"]

    lat, lng = data.location[0], data.location[1]
    dist = geodesic(REF_LOCATION, (lat, lng)).miles
    location = geolocator.reverse(f"{lat}, {lng}")

    if dist > GEOFENCE_MILES and MAILGUN_DOMAIN and MAILGUN_API_KEY:
        requests.post(
            f"https://api.mailgun.net/v3/{MAILGUN_DOMAIN}/messages",
            auth=("api", MAILGUN_API_KEY),
            data={
                "from": f"Location Bot <bot@{MAILGUN_DOMAIN}>",
                "to": [ALERT_EMAIL],
                "subject": "Warning! Object Beyond Limit",
                "text": (
                    f"Your object is roaming beyond the limit at a distance of "
                    f"{dist:.2f} miles.\nAddress: {location.address}"
                ),
            },
        )

    try:
        n_docs = await _sensor.estimated_document_count()
        await _sensor.update_one(
            {"_id": int(n_docs)},
            {"$set": {"loc1": lat, "loc2": lng}},
            upsert=True,
        )
        return JSONResponse(content={"Success": True})
    except Exception:
        raise HTTPException(status_code=500, detail={"error": "Database write failed"})


@app.get("/loc")
async def sensor_get():
    """Return the most recent location with distance and reverse-geocoded address."""
    _db = await MDBClient.get_db()
    _sensor = _db["project"]

    try:
        n_docs = await _sensor.estimated_document_count()
        latest_doc_id = int(n_docs) - 1
        data = await _sensor.find_one({"_id": latest_doc_id}, {"_id": False})
        j_resp = jsonable_encoder(data)

        lat, lng = j_resp["loc1"], j_resp["loc2"]
        dist = geodesic(REF_LOCATION, (lat, lng)).miles
        location = geolocator.reverse(f"{lat}, {lng}")

        return JSONResponse(content={
            "Latitude": lat,
            "Longitude": lng,
            "Distance_miles": round(dist, 4),
            "Address": location.address,
        })
    except Exception:
        raise HTTPException(status_code=404, detail={"error": "No location data found"})
