# Drone-to-Drone Communication using NS-3 and 5G NR

This project demonstrates how to create a simple drone-to-drone communication system using NS-3 network simulator and 5G New Radio (NR) technology. It's designed for beginners who want to understand how signal extraction and wireless communication works in drone swarms.

## 🚁 What This Project Does

- **Simulates multiple drones** that can detect each other using radio signals
- **Monitors signal strength (RSRP)** and **signal quality (SINR)** between drones
- **Demonstrates power control** for battery efficiency
- **Shows dynamic movement** and how it affects communication
- **Logs communication data** for analysis

## 📁 Project Structure

```
├── drone-node.h                    # Header file for DroneNode class
├── drone-node.cc                   # Implementation of DroneNode class
├── drone-communication-example.cc  # Main simulation script
├── Makefile                        # Build configuration
└── README.md                       # This file
```

## 🎯 Key Features from NR UE PHY

### Signal Extraction Points
1. **RSRP (Reference Signal Received Power)** - How strong the signal is
2. **SINR (Signal-to-Interference-plus-Noise Ratio)** - How clear the signal is
3. **Automatic drone detection** - Finding nearby drones
4. **Power control** - Optimizing battery usage
5. **Signal quality monitoring** - Real-time communication assessment

### DroneNode Class - Simplified Interface

The `DroneNode` class wraps the complex NR UE PHY functionality into easy-to-use methods:

```cpp
// Create and initialize a drone
Ptr<DroneNode> drone = CreateObject<DroneNode>();
drone->Initialize(node, Vector3D(x, y, z), droneId);

// Set transmission power (important for battery life)
drone->SetTransmissionPower(20.0); // 20 dBm

// Move the drone
drone->MoveTo(Vector3D(newX, newY, newZ));

// Check nearby drones
auto nearbyDrones = drone->GetNearbyDrones();

// Send a message to another drone
drone->SendMessage(targetDroneId, "Hello!");
```

## 🔧 Installation and Setup

### Prerequisites
- Ubuntu 18.04+ or similar Linux distribution
- NS-3 network simulator (version 3.30+)
- GCC compiler with C++17 support

### Install Dependencies
```bash
# Install basic build tools
make install-deps

# Install NS-3 (if not already installed)
# Follow the official NS-3 installation guide
```

### Build the Project
```bash
# Build the simulation
make all

# Or build and run with default settings
make run
```

## 🚀 Running the Simulation

### Basic Usage
```bash
# Run with 3 drones for 60 seconds
./drone-communication-example

# Run with custom parameters
./drone-communication-example --numDrones=5 --simulationTime=120 --enableLogging=true
```

### Command Line Options
- `--numDrones`: Number of drones in simulation (default: 3)
- `--simulationTime`: Simulation duration in seconds (default: 60)
- `--enableLogging`: Enable detailed logging (default: true)

## 📊 Understanding the Output

### Real-time Logs
```
Time: 5.2s - Drone 1 detected drone 2 with signal strength -65.3 dBm
Time: 5.2s - Drone 1 signal quality to drone 2 changed from -999 to 15.7 dB
Time: 10.0s - Communication successful between drone 1 and drone 2
```

### Final Statistics
```
=== SIMULATION STATISTICS ===
Drone 1:
  - Total detections: 4
  - Average signal strength: -68.5 dBm
  - Average signal quality: 12.3 dB

Drone 2:
  - Total detections: 3
  - Average signal strength: -72.1 dBm
  - Average signal quality: 8.9 dB
```

## 📈 Key Metrics Explained

### Signal Strength (RSRP)
- **Good**: > -70 dBm (strong signal, close distance)
- **Fair**: -70 to -85 dBm (moderate signal, medium distance)
- **Poor**: < -85 dBm (weak signal, far distance)

### Signal Quality (SINR)
- **Excellent**: > 20 dB (very clear communication)
- **Good**: 10-20 dB (good communication quality)
- **Fair**: 0-10 dB (acceptable with some interference)
- **Poor**: < 0 dB (difficult communication)

## 🎛️ Customization for Your Needs

### Modify Drone Behavior
```cpp
// In drone-communication-example.cc

// Change initial positions
Vector3D position(i * 200.0, i * 50.0, 100.0); // Spread them out more

// Adjust transmission power
drone->SetTransmissionPower(15.0); // Lower power for battery saving

// Create custom movement patterns
Simulator::Schedule(Seconds(10.0), &MoveDrone, drone, Vector3D(x, y, z));
```

### Adjust Signal Thresholds
```cpp
// In drone-node.cc, modify these constants:
const double DroneNode::MIN_SIGNAL_STRENGTH = -90.0;  // More sensitive detection
const double DroneNode::MIN_SIGNAL_QUALITY = -5.0;    // Lower quality threshold
```

### Add New Features
```cpp
// Example: Add altitude-based power control
void DroneNode::AdjustPowerByAltitude()
{
    Vector3D pos = GetPosition();
    double powerAdjustment = pos.z / 10.0; // 1 dBm per 10m altitude
    SetTransmissionPower(m_basePower + powerAdjustment);
}
```

## 🧪 Simulation Scenarios

### Scenario 1: Basic Detection
- 3 drones in a line
- Static positions
- Observe signal strength vs distance

### Scenario 2: Dynamic Movement
- Drones move closer and farther
- Monitor connection quality changes
- Test communication reliability

### Scenario 3: Swarm Behavior
- 5+ drones in formation
- Circular or random movement patterns
- Multi-hop communication testing

## 🔍 Debugging Tips

### Common Issues
1. **No drone detections**: Check if transmission power is sufficient
2. **Poor signal quality**: Reduce distance between drones
3. **Build errors**: Verify NS-3 installation and paths in Makefile

### Debugging Commands
```bash
# Enable detailed logging
export NS_LOG="DroneNode=level_all|prefix_time"
./drone-communication-example

# Run with GDB debugger
gdb ./drone-communication-example
```

## 📚 Learning Path for Beginners

### Step 1: Understand the Basics
- Run the example with default settings
- Observe the log outputs
- Understand RSRP and SINR concepts

### Step 2: Modify Parameters
- Change number of drones
- Adjust transmission power
- Modify simulation time

### Step 3: Experiment with Movement
- Create new movement patterns
- Test different drone formations
- Analyze signal changes with distance

### Step 4: Add New Features
- Implement message routing
- Add battery consumption models
- Create formation control algorithms

## 🤝 Contributing

This is a learning project! Feel free to:
- Add new drone behaviors
- Improve signal processing algorithms
- Create new simulation scenarios
- Add data visualization features

## 📖 Further Reading

- [NS-3 Documentation](https://www.nsnam.org/documentation/)
- [5G NR PHY Layer Basics](https://www.3gpp.org/)
- [Drone Communication Research Papers](https://scholar.google.com/)

## ❓ FAQ

**Q: Can I use this for real drones?**
A: This is a simulation. For real drones, you'd need actual 5G NR hardware and different software stack.

**Q: How accurate are the signal models?**
A: NS-3 provides realistic signal propagation models, but real-world conditions may vary.

**Q: Can I simulate larger swarms?**
A: Yes, but computational complexity increases. Start small and scale up gradually.

**Q: What about interference from other sources?**
A: You can add interference models by modifying the spectrum settings in NS-3.

---

Happy drone simulation! 🚁📡