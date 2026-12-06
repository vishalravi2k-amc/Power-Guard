"""PowerGuard prototype telemetry API.

Receives two-load ESP32 readings and stores them in a local SQLite database.
Run from the repository root:
    python -m pip install -r backend/requirements.txt
    uvicorn backend.main:app --host 0.0.0.0 --port 8000
"""

from __future__ import annotations

import json
import sqlite3
import time
from pathlib import Path
from typing import Any

from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field

ROOT = Path(__file__).resolve().parent
DB_PATH = ROOT / "telemetry.sqlite3"

app = FastAPI(title="PowerGuard Telemetry API", version="0.1.0")
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],  # Restrict to the deployed dashboard origin before public deployment.
    allow_methods=["GET", "POST"],
    allow_headers=["*"],
)


class LoadSample(BaseModel):
    voltage_v: float = Field(ge=0, le=40)
    current_a: float = Field(ge=0, le=50)
    power_w: float = Field(ge=0, le=2000)


class TelemetrySample(BaseModel):
    device_id: str = Field(min_length=1, max_length=80)
    uptime_ms: int = Field(ge=0)
    load1: LoadSample
    load2: LoadSample


def connect() -> sqlite3.Connection:
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row
    return conn


def initialise() -> None:
    with connect() as conn:
        conn.execute(
            """
            CREATE TABLE IF NOT EXISTS telemetry (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                received_at REAL NOT NULL,
                device_id TEXT NOT NULL,
                uptime_ms INTEGER NOT NULL,
                load1_json TEXT NOT NULL,
                load2_json TEXT NOT NULL
            )
            """
        )
        conn.execute(
            "CREATE INDEX IF NOT EXISTS idx_telemetry_device_time "
            "ON telemetry(device_id, received_at)"
        )


initialise()


@app.get("/api/health")
def health() -> dict[str, str]:
    return {"status": "ok", "service": "powerguard-telemetry"}


@app.post("/api/telemetry")
def receive_telemetry(sample: TelemetrySample) -> dict[str, Any]:
    received_at = time.time()
    with connect() as conn:
        cursor = conn.execute(
            """
            INSERT INTO telemetry
            (received_at, device_id, uptime_ms, load1_json, load2_json)
            VALUES (?, ?, ?, ?, ?)
            """,
            (
                received_at,
                sample.device_id,
                sample.uptime_ms,
                sample.load1.model_dump_json(),
                sample.load2.model_dump_json(),
            ),
        )
        row_id = cursor.lastrowid
    return {"accepted": True, "id": row_id, "received_at": received_at}


@app.get("/api/latest")
def latest(device_id: str = "powerguard-prototype-01") -> dict[str, Any]:
    with connect() as conn:
        row = conn.execute(
            """
            SELECT id, received_at, device_id, uptime_ms, load1_json, load2_json
            FROM telemetry WHERE device_id = ?
            ORDER BY received_at DESC LIMIT 1
            """,
            (device_id,),
        ).fetchone()

    if row is None:
        raise HTTPException(status_code=404, detail="No telemetry received for this device yet")

    return {
        "id": row["id"],
        "received_at": row["received_at"],
        "device_id": row["device_id"],
        "uptime_ms": row["uptime_ms"],
        "load1": json.loads(row["load1_json"]),
        "load2": json.loads(row["load2_json"]),
    }


@app.get("/api/history")
def history(device_id: str = "powerguard-prototype-01", limit: int = 120) -> dict[str, Any]:
    limit = max(1, min(limit, 1000))
    with connect() as conn:
        rows = conn.execute(
            """
            SELECT id, received_at, device_id, uptime_ms, load1_json, load2_json
            FROM telemetry WHERE device_id = ?
            ORDER BY received_at DESC LIMIT ?
            """,
            (device_id, limit),
        ).fetchall()

    samples = [
        {
            "id": row["id"],
            "received_at": row["received_at"],
            "device_id": row["device_id"],
            "uptime_ms": row["uptime_ms"],
            "load1": json.loads(row["load1_json"]),
            "load2": json.loads(row["load2_json"]),
        }
        for row in reversed(rows)
    ]
    return {"device_id": device_id, "samples": samples}
