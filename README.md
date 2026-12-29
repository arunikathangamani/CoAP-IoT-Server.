# CoAP-IoT-Server

A C-based server-side implementation of a CoAP (Constrained Application Protocol) IoT server developed using UDP socket programming on port `5683`.

## Overview
- **Role / Focus:** Server-side implementation (`server9.c`)
- **Transport Protocol:** UDP (`SOCK_DGRAM`) on port `5683`
- **I/O Multiplexing:** Uses `select()` to handle interactive terminal menu input and incoming client UDP packets simultaneously
- **Client Setup:** The client was provided as a pre-compiled (unopenable/binary) executable file; all source code in this repository covers the server side and response logic.

## Interactive Server Menu Display Options
The server terminal displays a live dashboard showing:
- **Server Status:** `STARTED` or `STOPPED`
- **Current Sensor Data:**
  - Temperature: `23.10`
  - Humidity: `20`
- **Request Metrics:**
  - Temperature Requests
  - Humidity Requests
  - Temperature + Humidity Requests
  - Total Requests
- **Menu Controls:**
  1. `START` – Starts processing incoming client requests
  2. `STOP` – Stops processing client requests (requests are ignored while stopped)
  3. `SHUTDOWN` – Closes the UDP socket and exits the server cleanly

## Supported Requests & CoAP Response / Error Codes
The server accepts CoAP `GET` requests (code `1`) matching the options `temp` / `temperature` and/or `hum` / `humidity` (case-insensitive).

| Condition | CoAP Response / Error Code | Hex / Decimal Value | Server Behavior |
| :--- | :--- | :--- | :--- |
| Valid `GET` for temperature, humidity, or both | **2.05 Content** | `69` (`0x45`) | Sends packed 4-byte sensor payload in network byte order (`htonl`) and increments request counter |
| Invalid CoAP version (`version > 1`) | *Ignored* | — | Request is logged and ignored |
| Invalid Token Length (`TKL > 8`, i.e. 9–15) | **4.00 Bad Request** | `0x80` | Sends error response with `token_length = 0` |
| Non-`GET` method (`POST`, `PUT`, `DELETE`, etc.) | **4.03 Forbidden** | `0x83` | Rejects request since only `GET` is allowed |
| Unsupported / missing parameter option | **5.03 Service Unavailable** | `0xA3` | Sends empty payload with original option echoed back |

## Repository Files
- `server9.c` – Final server-side source code with menu display, metrics, and CoAP validation/response handling
- `.gitignore` – Excludes local compiled binaries and build artifacts

## How to Compile & Run
1. Compile the server:
   ```bash
   gcc server9.c -o server9
