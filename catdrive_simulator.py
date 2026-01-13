"""
CatDrive Navigation Simulator
Untuk test ESP8266 tanpa Android app

Cara pakai:
1. Upload esp8266_catdrive_nav.ino ke ESP8266
2. Catat IP Address ESP8266 dari Serial Monitor
3. Jalankan script ini: python catdrive_simulator.py
4. Masukkan IP Address ESP8266
5. Gunakan perintah interaktif untuk kirim navigasi
"""

import socket
import json
import base64
import time
import sys

# Dummy navigation icons (32x32 monochrome bitmaps)
ICON_STRAIGHT = bytes([
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x80, 0x00, 0x00, 0x03, 0xC0, 0x00,
    0x00, 0x07, 0xE0, 0x00, 0x00, 0x0F, 0xF0, 0x00,
    0x00, 0x1F, 0xF8, 0x00, 0x00, 0x3F, 0xFC, 0x00,
    0x00, 0x7F, 0xFE, 0x00, 0x00, 0xFF, 0xFF, 0x00,
    0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00,
    0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00,
    0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00,
    0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00,
    0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00,
    0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00,
    0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
])

ICON_LEFT = bytes([
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x04, 0x00, 0x00, 0x00, 0x0C, 0x00, 0x00,
    0x00, 0x1C, 0x00, 0x00, 0x00, 0x3F, 0xFF, 0xF0,
    0x00, 0x7F, 0xFF, 0xF0, 0x00, 0xFF, 0xFF, 0xF0,
    0x00, 0x3C, 0x03, 0xC0, 0x00, 0x1C, 0x03, 0xC0,
    0x00, 0x0C, 0x03, 0xC0, 0x00, 0x04, 0x03, 0xC0,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
])

ICON_RIGHT = bytes([
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x30, 0x00,
    0x00, 0x00, 0x38, 0x00, 0x0F, 0xFF, 0xFC, 0x00,
    0x0F, 0xFF, 0xFE, 0x00, 0x0F, 0xFF, 0xFF, 0x00,
    0x03, 0xC0, 0x3C, 0x00, 0x03, 0xC0, 0x38, 0x00,
    0x03, 0xC0, 0x30, 0x00, 0x03, 0xC0, 0x20, 0x00,
    0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
])

ICONS = {
    "straight": ICON_STRAIGHT,
    "left": ICON_LEFT,
    "right": ICON_RIGHT,
}

class CatDriveSimulator:
    def __init__(self, host, port=9600):
        self.host = host
        self.port = port
        self.socket = None
        
    def connect(self):
        try:
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.socket.settimeout(5)
            self.socket.connect((self.host, self.port))
            print(f"Connected to {self.host}:{self.port}")
            return True
        except Exception as e:
            print(f"Connection failed: {e}")
            return False
    
    def send(self, data):
        if not self.socket:
            print("Not connected!")
            return
        try:
            json_str = json.dumps(data) + "\r\n"
            self.socket.send(json_str.encode())
            print(f"Sent: {json_str.strip()}")
        except Exception as e:
            print(f"Send failed: {e}")
    
    def send_navigation(self, road, distance, direction="straight", sub_road="", eta="", ete="", total_dist=""):
        icon_b64 = ""
        if direction in ICONS:
            icon_b64 = base64.b64encode(ICONS[direction]).decode()
        
        nav = {
            "navigation": {
                "next_road": road,
                "next_road_sub": sub_road,
                "next_road_distance": distance,
                "eta": eta,
                "ete": ete,
                "distance": total_dist,
                "icon": icon_b64
            }
        }
        self.send(nav)
    
    def send_speed(self, speed):
        self.send({"speed": speed})
    
    def send_preferences(self, backlight=True, speed_limit=60):
        self.send({
            "preferences": {
                "display_backlight": backlight,
                "speed_limit": speed_limit
            }
        })
    
    def demo(self):
        """Run demo navigation sequence"""
        routes = [
            ("straight", "Jl. Soekarno Hatta", "500m", "ke Bundaran", "15:30", "10 min", "5 km"),
            ("straight", "Jl. Soekarno Hatta", "300m", "", "15:30", "8 min", "4.5 km"),
            ("right", "Belok Kanan", "100m", "ke Jl. Sudirman", "15:32", "6 min", "4 km"),
            ("straight", "Jl. Sudirman", "1.2km", "", "15:35", "5 min", "3.5 km"),
            ("left", "Belok Kiri", "200m", "ke Jl. Thamrin", "15:38", "3 min", "2 km"),
            ("straight", "Jl. Thamrin", "800m", "", "15:40", "2 min", "1 km"),
            ("straight", "Tujuan", "50m", "di sebelah kanan", "15:42", "1 min", "50 m"),
        ]
        
        print("\n=== Running Demo Navigation ===\n")
        
        for i, (direction, road, dist, sub, eta, ete, total) in enumerate(routes):
            speed = 30 + (i * 5) % 30
            self.send_speed(speed)
            time.sleep(0.5)
            self.send_navigation(road, dist, direction, sub, eta, ete, total)
            print(f"Step {i+1}: {road} - {dist}")
            time.sleep(3)
        
        print("\n=== Demo Complete ===\n")
    
    def close(self):
        if self.socket:
            self.socket.close()
            print("Disconnected")

def main():
    print("=" * 50)
    print("   CatDrive Navigation Simulator")
    print("   Untuk testing ESP8266 Navigation Display")
    print("=" * 50)
    
    host = input("\nMasukkan IP Address ESP8266: ").strip()
    if not host:
        host = "192.168.1.100"
    
    sim = CatDriveSimulator(host)
    if not sim.connect():
        return
    
    print("\nCommands:")
    print("  demo          - Run demo navigation")
    print("  nav <road> <dist> [direction] - Send navigation")
    print("  speed <km/h>  - Send speed")
    print("  pref <on/off> <limit> - Send preferences")
    print("  quit          - Exit")
    print()
    
    while True:
        try:
            cmd = input("> ").strip().lower()
            
            if cmd == "quit" or cmd == "exit":
                break
            elif cmd == "demo":
                sim.demo()
            elif cmd.startswith("nav "):
                parts = cmd.split()[1:]
                if len(parts) >= 2:
                    road = parts[0]
                    dist = parts[1]
                    direction = parts[2] if len(parts) > 2 else "straight"
                    sim.send_navigation(road, dist, direction)
            elif cmd.startswith("speed "):
                speed = int(cmd.split()[1])
                sim.send_speed(speed)
            elif cmd.startswith("pref "):
                parts = cmd.split()[1:]
                backlight = parts[0] == "on" if len(parts) > 0 else True
                limit = int(parts[1]) if len(parts) > 1 else 60
                sim.send_preferences(backlight, limit)
            else:
                print("Unknown command")
        except KeyboardInterrupt:
            break
        except Exception as e:
            print(f"Error: {e}")
    
    sim.close()

if __name__ == "__main__":
    main()
