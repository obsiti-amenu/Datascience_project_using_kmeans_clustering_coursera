/* 
 * Simple Drone-to-Drone Communication Example using NS-3 and NR
 * 
 * This example demonstrates how to set up multiple drones that can detect
 * and communicate with each other using 5G NR technology.
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/nr-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "drone-node.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("DroneCommExample");

// Global variables for data collection
std::map<uint16_t, std::vector<double>> g_signalStrengthData;
std::map<uint16_t, std::vector<double>> g_signalQualityData;
std::map<uint16_t, uint32_t> g_droneDetectionCount;

// Callback functions for monitoring drone communication
void OnNewDroneDetected(Ptr<DroneNode> detector, uint16_t detectedDroneId, double signalStrength)
{
    NS_LOG_INFO("Time: " << Simulator::Now().GetSeconds() 
                << "s - Drone " << detector->GetDroneId() 
                << " detected drone " << detectedDroneId 
                << " with signal strength " << signalStrength << " dBm");
    
    g_droneDetectionCount[detector->GetDroneId()]++;
    g_signalStrengthData[detector->GetDroneId()].push_back(signalStrength);
}

void OnSignalQualityChanged(Ptr<DroneNode> drone, uint16_t targetDroneId, 
                           double oldQuality, double newQuality)
{
    NS_LOG_INFO("Time: " << Simulator::Now().GetSeconds() 
                << "s - Drone " << drone->GetDroneId() 
                << " signal quality to drone " << targetDroneId 
                << " changed from " << oldQuality << " to " << newQuality << " dB");
    
    g_signalQualityData[drone->GetDroneId()].push_back(newQuality);
}

// Function to move drones in a simple pattern
void MoveDrone(Ptr<DroneNode> drone, Vector3D newPos)
{
    drone->MoveTo(newPos);
    NS_LOG_INFO("Time: " << Simulator::Now().GetSeconds() 
                << "s - Drone " << drone->GetDroneId() 
                << " moved to position (" << newPos.x << ", " << newPos.y << ", " << newPos.z << ")");
}

// Function to test communication between drones
void TestCommunication(Ptr<DroneNode> sender)
{
    auto nearbyDrones = sender->GetNearbyDrones();
    
    if (!nearbyDrones.empty())
    {
        // Try to send a message to the strongest signal drone
        const auto* strongest = sender->GetStrongestSignalDrone();
        if (strongest)
        {
            std::string message = "Hello from drone " + std::to_string(sender->GetDroneId());
            bool success = sender->SendMessage(strongest->droneId, message);
            
            if (success)
            {
                NS_LOG_INFO("Time: " << Simulator::Now().GetSeconds() 
                           << "s - Communication successful between drone " 
                           << sender->GetDroneId() << " and drone " << strongest->droneId);
            }
        }
    }
    
    // Schedule next communication test
    Simulator::Schedule(Seconds(5.0), &TestCommunication, sender);
}

// Function to print simulation statistics
void PrintStatistics()
{
    std::cout << "\n=== SIMULATION STATISTICS ===" << std::endl;
    
    for (const auto& pair : g_droneDetectionCount)
    {
        uint16_t droneId = pair.first;
        uint32_t detectionCount = pair.second;
        
        std::cout << "Drone " << droneId << ":" << std::endl;
        std::cout << "  - Total detections: " << detectionCount << std::endl;
        
        if (g_signalStrengthData.find(droneId) != g_signalStrengthData.end())
        {
            auto& strengths = g_signalStrengthData[droneId];
            if (!strengths.empty())
            {
                double avgStrength = 0.0;
                for (double strength : strengths)
                {
                    avgStrength += strength;
                }
                avgStrength /= strengths.size();
                std::cout << "  - Average signal strength: " << avgStrength << " dBm" << std::endl;
            }
        }
        
        if (g_signalQualityData.find(droneId) != g_signalQualityData.end())
        {
            auto& qualities = g_signalQualityData[droneId];
            if (!qualities.empty())
            {
                double avgQuality = 0.0;
                for (double quality : qualities)
                {
                    avgQuality += quality;
                }
                avgQuality /= qualities.size();
                std::cout << "  - Average signal quality: " << avgQuality << " dB" << std::endl;
            }
        }
        std::cout << std::endl;
    }
}

int main(int argc, char *argv[])
{
    // Parse command line arguments
    uint32_t numDrones = 3;
    double simulationTime = 60.0; // seconds
    bool enableLogging = true;
    
    CommandLine cmd;
    cmd.AddValue("numDrones", "Number of drones in simulation", numDrones);
    cmd.AddValue("simulationTime", "Simulation time in seconds", simulationTime);
    cmd.AddValue("enableLogging", "Enable NS-3 logging", enableLogging);
    cmd.Parse(argc, argv);
    
    // Configure logging
    if (enableLogging)
    {
        LogComponentEnable("DroneCommExample", LOG_LEVEL_INFO);
        LogComponentEnable("DroneNode", LOG_LEVEL_INFO);
    }
    
    NS_LOG_INFO("Starting drone communication simulation with " << numDrones << " drones");
    
    // Create nodes for the drones
    NodeContainer droneNodes;
    droneNodes.Create(numDrones);
    
    // Create DroneNode objects
    std::vector<Ptr<DroneNode>> drones;
    
    for (uint32_t i = 0; i < numDrones; ++i)
    {
        Ptr<DroneNode> drone = CreateObject<DroneNode>();
        
        // Position drones in a line with 100m spacing, 50m height
        Vector3D position(i * 100.0, 0.0, 50.0);
        
        // Initialize the drone
        drone->Initialize(droneNodes.Get(i), position, i + 1);
        
        // Set transmission power (higher for longer range)
        drone->SetTransmissionPower(20.0); // 20 dBm
        
        // Connect to trace sources
        drone->TraceConnectWithoutContext("NewDroneDetected", 
            MakeCallback(&OnNewDroneDetected));
        drone->TraceConnectWithoutContext("SignalQualityChanged", 
            MakeCallback(&OnSignalQualityChanged));
        
        drones.push_back(drone);
        
        NS_LOG_INFO("Created drone " << (i + 1) << " at position " << position);
    }
    
    // Schedule drone movements to create dynamic scenarios
    if (numDrones >= 2)
    {
        // Move drone 2 closer to drone 1 after 10 seconds
        Simulator::Schedule(Seconds(10.0), &MoveDrone, drones[1], Vector3D(50.0, 0.0, 50.0));
        
        // Move drone 2 away after 30 seconds
        Simulator::Schedule(Seconds(30.0), &MoveDrone, drones[1], Vector3D(150.0, 50.0, 60.0));
    }
    
    if (numDrones >= 3)
    {
        // Move drone 3 in a circular pattern
        for (double t = 15.0; t < simulationTime; t += 5.0)
        {
            double angle = (t - 15.0) * 0.2; // Slow rotation
            double x = 200.0 + 50.0 * cos(angle);
            double y = 50.0 * sin(angle);
            Simulator::Schedule(Seconds(t), &MoveDrone, drones[2], Vector3D(x, y, 55.0));
        }
    }
    
    // Schedule periodic communication tests for each drone
    for (auto drone : drones)
    {
        Simulator::Schedule(Seconds(5.0), &TestCommunication, drone);
    }
    
    // Schedule statistics printing
    Simulator::Schedule(Seconds(simulationTime - 1.0), &PrintStatistics);
    
    // Run the simulation
    NS_LOG_INFO("Running simulation for " << simulationTime << " seconds");
    Simulator::Stop(Seconds(simulationTime));
    Simulator::Run();
    
    // Print final statistics
    PrintStatistics();
    
    // Clean up
    Simulator::Destroy();
    
    std::cout << "\nSimulation completed successfully!" << std::endl;
    return 0;
}