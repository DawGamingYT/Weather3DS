# ☀️ Weather3DS

🎮 **Platform:** Nintendo 3DS / 2DS | 💻 **Language:** C / citro2d | 📦 **Format:** `.cia`

**Weather3DS** is a live Wi-Fi weather application for the Nintendo 3DS. Check real-time temperature, wind speed, humidity, and animated pixel art weather scenes (sun, clouds, rain, snow) for Marseille or any city worldwide!

---

## ✨ Features

* **Live Weather Data (`wttr.in`):** Fetches real-time temperature (`°C`), condition, wind speed, and humidity over Wi-Fi.
* **Animated Pixel Art Scenes:** Dynamic sky colors and animations on the top screen (`400×240`) matching current weather conditions.
* **Quick City Shortcuts:** Instant one-tap forecasts for **Marseille** (default), **Paris**, **Lyon**, and **Tokyo**.
* **Built-In AZERTY Touch Keyboard:** Search for any city in the world without leaving the app.
* Runs smoothly at **60 FPS** on both Old 3DS/2DS and New 3DS/2DS.

---

## 🎮 Controls

| Input | Action |
| :--- | :--- |
| **Marseille / Paris / Lyon / Tokyo** (Touch) | Instantly load weather for that city |
| **SEARCH CITY** (Touch) | Open the built-in AZERTY keyboard to type any city name |
| **Start** | Exit to HOME Menu |

---

## 📥 Installation (Nintendo 3DS with Luma3DS)

### Option A: Wireless Install via QR Code (FBI)
1. Ensure your 3DS is connected to Wi-Fi and open **FBI**.
2. Go to **Remote Install** > **Scan QR Code**.
3. Scan the QR code below (or from the **[Releases](../../releases/latest)** page) and confirm installation:

![FBI QR Code](../../releases/download/latest/qr.png)

### Option B: Manual Install via SD Card
1. Go to the **[Releases](../../releases/latest)** page and download **`Weather3DS.cia`**.
2. Copy **`Weather3DS.cia`** to your 3DS SD card (e.g. inside the `cias/` folder).
3. Open **FBI** on your 3DS, navigate to `SD` > `cias/`, select **`Weather3DS.cia`**, and choose **Install and delete CIA**.

---

## 🛠️ Automated Cloud Build
Every commit automatically compiles the `.cia` file, custom sun/cloud icon & banner, and QR code using **GitHub Actions**, **devkitARM**, **citro2d**, **bannertool**, and **makerom**.
