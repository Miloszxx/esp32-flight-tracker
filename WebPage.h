#pragma once

#include <Arduino.h>

const char SETUP_PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport"
          content="width=device-width, initial-scale=1.0">

    <title>Flight Tracker Setup</title>

    <style>
        * {
            box-sizing: border-box;
        }

        body {
            margin: 0;
            padding: 24px;
            min-height: 100vh;
            display: flex;
            align-items: center;
            justify-content: center;
            background: #0c111b;
            color: #e8edf5;
            font-family: -apple-system, BlinkMacSystemFont,
                         "Segoe UI", sans-serif;
        }

        main {
            width: 100%;
            max-width: 420px;
        }

        .logo {
            color: #54d6bd;
            font-size: 32px;
        }

        h1 {
            font-size: 28px;
            margin: 12px 0 6px;
        }

        p {
            color: #94a3b8;
            font-size: 15px;
            line-height: 1.5;
        }

        .panel {
            margin-top: 28px;
            padding: 24px;
            background: #151d2b;
            border: 1px solid #293447;
            border-radius: 16px;
        }

        label {
            display: block;
            margin-bottom: 8px;
            font-size: 14px;
            font-weight: 500;
        }

        input {
            width: 100%;
            padding: 14px;
            margin-bottom: 20px;
            border: 1px solid #354258;
            border-radius: 8px;
            background: #0c111b;
            color: #ffffff;
            font-size: 16px;
        }

        input:focus {
            outline: 2px solid #54d6bd;
        }

        button {
            width: 100%;
            padding: 15px;
            border: none;
            border-radius: 8px;
            background: #54d6bd;
            color: #09241f;
            font-size: 16px;
            font-weight: 600;
            cursor: pointer;
        }

        button:disabled {
            opacity: 0.6;
        }

        .footer {
            text-align: center;
            font-size: 12px;
            margin-top: 24px;
            color: #8290a5;
        }

        #status {
            margin-bottom: 0;
        }
    </style>
</head>

<body>
    <main>
        <div class="logo">&#9992;</div>

        <h1>Flight Tracker</h1>
        <p>Connect your device to a Wi-Fi network.</p>

        <div class="panel">
            <form id="setup">
                <label for="ssid">Network name</label>
                <input
                    id="ssid"
                    name="ssid"
                    placeholder="Wi-Fi SSID"
                    maxlength="32"
                    required
                >

                <label for="password">Password</label>
                <input
                    id="password"
                    name="password"
                    type="password"
                    placeholder="Wi-Fi password"
                    maxlength="63"
                >

                <button type="submit" id="submit">
                    Save &amp; Connect
                </button>

                <p id="status" role="status"></p>
            </form>
        </div>

        <div class="footer">
            ESP32 Flight Tracker &middot; Network setup
        </div>
    </main>

    <script>
        const form = document.getElementById("setup");
        const button = document.getElementById("submit");
        const status = document.getElementById("status");

        form.addEventListener("submit", async (event) => {
            event.preventDefault();

            button.disabled = true;
            status.textContent = "Sending settings...";

            try {
                const response = await fetch("/connect", {
                    method: "POST",
                    body: new URLSearchParams(new FormData(form))
                });

                status.textContent = await response.text();

                if (!response.ok) {
                    button.disabled = false;
                    return;
                }

                setTimeout(() => {
                    button.disabled = false;
                }, 16000);
            } catch {
                status.textContent =
                    "Check the device display for connection status.";

                button.disabled = false;
            }
        });
    </script>
</body>
</html>
)HTML";