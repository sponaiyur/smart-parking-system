from flask import Flask, render_template, jsonify
import time
import serial
import json
from datetime import datetime
import time
import threading

app = Flask(__name__)
arduino = None
arduino_connected = False

sensor_data = {
    'objectDetected': 0,
    'slot1': 'green',
    'slot2': 'green',
    'message': 'Welcome! Slot Available',
    'vacant': 2,
    'lastUpdate': 'Never',
    'connected': False
}

def connect_arduino():
    global arduino, arduino_connected
    try:
        # Common ports - adjust based on your system
        ports = ['COM3','COM6']
        for port in ports:
            try:
                arduino = serial.Serial(port, 9600, timeout=1)
                time.sleep(2)  # Wait for Arduino to initialize
                print(f"✅ Connected to Arduino on {port}")
                arduino_connected = True
                return True
            except:
                continue
        
        print("❌ Could not connect to Arduino")
        print("💡 Make sure Arduino is connected and check the COM port")
        return False
    except Exception as e:
        print(f"Arduino connection error: {e}")
        return False

def read_arduino_data():
    global sensor_data, arduino_connected
    
    while True:
        try:
            if arduino and arduino_connected:
                if arduino.in_waiting > 0:
                    line = arduino.readline().decode('utf-8').strip()
                    
                    # Parse JSON data from Arduino
                    if line.startswith('{') and line.endswith('}'):
                        try:
                            data = json.loads(line)
                            sensor_data.update(data)
                            sensor_data['message'] = "Please proceed to parking" if sensor_data['vacant'] and sensor_data['objectDetected'] else \
                                                     "Welcome! Slots Available" if sensor_data['vacant'] else \
                                                     "Parking full"
                            sensor_data['lastUpdate'] = datetime.now().strftime('%H:%M:%S')
                            sensor_data['connected'] = True
                            print(sensor_data)
                            #print(f"Object: {sensor_data['objectDetected']}")
                        except json.JSONDecodeError:
                            print(f"Invalid JSON: {line}")
            else:
                sensor_data['connected'] = False
                # Try to reconnect every 5 seconds
                time.sleep(5)
                connect_arduino()
                
        except Exception as e:
            print(f"Error reading Arduino data: {e}")
            arduino_connected = False
            sensor_data['connected'] = False
            time.sleep(2)
        
        time.sleep(0.1)

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/api/data')
def get_data():
    return jsonify(sensor_data)

if __name__ == '__main__':
    print("🔌 Connecting to Arduino...")
    connect_arduino()

    arduino_thread = threading.Thread(target=read_arduino_data,daemon=True)
    arduino_thread.start()

    app.run(host='0.0.0.0', port=5000, debug=True, use_reloader=False)

    app.run(debug=False)

