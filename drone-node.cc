#include "drone-node.h"
#include "ns3/log.h"
#include "ns3/simulator.h"
#include "ns3/constant-position-mobility-model.h"
#include "ns3/nr-spectrum-phy.h"
#include "ns3/nr-ue-net-device.h"
#include "ns3/double.h"
#include "ns3/boolean.h"

namespace ns3 {

NS_LOG_COMPONENT_DEFINE("DroneNode");
NS_OBJECT_ENSURE_REGISTERED(DroneNode);

// Define static constants
const double DroneNode::MIN_SIGNAL_STRENGTH = -100.0;  // -100 dBm minimum signal
const double DroneNode::MIN_SIGNAL_QUALITY = -10.0;    // -10 dB minimum SINR
const Time DroneNode::CLEANUP_INTERVAL = Seconds(5.0); // Clean up every 5 seconds

TypeId
DroneNode::GetTypeId()
{
    static TypeId tid = TypeId("ns3::DroneNode")
        .SetParent<Object>()
        .SetGroupName("Drone")
        .AddConstructor<DroneNode>()
        .AddAttribute("DetectionTimeout",
                      "Time before a drone detection expires",
                      TimeValue(Seconds(10.0)),
                      MakeTimeAccessor(&DroneNode::m_detectionTimeout),
                      MakeTimeChecker())
        .AddTraceSource("NewDroneDetected",
                        "A new drone has been detected",
                        MakeTraceSourceAccessor(&DroneNode::m_newDroneDetected),
                        "ns3::DroneNode::NewDroneDetectedCallback")
        .AddTraceSource("SignalQualityChanged",
                        "Signal quality to a drone has changed",
                        MakeTraceSourceAccessor(&DroneNode::m_signalQualityChanged),
                        "ns3::DroneNode::SignalQualityChangedCallback");
    return tid;
}

DroneNode::DroneNode()
    : m_droneId(0),
      m_transmissionPower(10.0), // Default 10 dBm
      m_detectionTimeout(Seconds(10.0))
{
    NS_LOG_FUNCTION(this);
}

DroneNode::~DroneNode()
{
    NS_LOG_FUNCTION(this);
    if (m_cleanupEvent.IsRunning())
    {
        m_cleanupEvent.Cancel();
    }
}

void
DroneNode::Initialize(Ptr<Node> node, Vector3D position, uint16_t droneId)
{
    NS_LOG_FUNCTION(this << node << position << droneId);
    
    m_node = node;
    m_droneId = droneId;
    
    // Set up mobility model for the drone
    Ptr<ConstantPositionMobilityModel> mobility = CreateObject<ConstantPositionMobilityModel>();
    mobility->SetPosition(Vector(position.x, position.y, position.z));
    m_node->AggregateObject(mobility);
    
    // Create and configure NR UE net device
    m_netDevice = CreateObject<NrUeNetDevice>();
    m_netDevice->SetNode(m_node);
    m_node->AddDevice(m_netDevice);
    
    // Get the NR UE PHY from the net device
    m_nrPhy = m_netDevice->GetPhy(0); // Assuming single BWP
    
    if (m_nrPhy)
    {
        // Set initial transmission power
        m_nrPhy->SetTxPower(m_transmissionPower);
        
        // Connect to trace sources for signal monitoring
        m_nrPhy->TraceConnectWithoutContext("ReportRsrp", 
            MakeCallback(&DroneNode::OnRsrpMeasurement, this));
        
        m_nrPhy->TraceConnectWithoutContext("DlDataSinr", 
            MakeCallback(&DroneNode::OnSinrMeasurement, this));
        
        NS_LOG_INFO("Drone " << m_droneId << " initialized at position " << position);
    }
    else
    {
        NS_LOG_ERROR("Failed to get NR PHY for drone " << m_droneId);
    }
    
    // Start periodic cleanup
    ScheduleCleanup();
}

void
DroneNode::SetTransmissionPower(double powerDbm)
{
    NS_LOG_FUNCTION(this << powerDbm);
    m_transmissionPower = powerDbm;
    
    if (m_nrPhy)
    {
        m_nrPhy->SetTxPower(powerDbm);
        NS_LOG_INFO("Drone " << m_droneId << " transmission power set to " << powerDbm << " dBm");
    }
}

double
DroneNode::GetTransmissionPower() const
{
    return m_transmissionPower;
}

void
DroneNode::MoveTo(Vector3D newPosition)
{
    NS_LOG_FUNCTION(this << newPosition);
    
    Ptr<MobilityModel> mobility = m_node->GetObject<MobilityModel>();
    if (mobility)
    {
        mobility->SetPosition(Vector(newPosition.x, newPosition.y, newPosition.z));
        NS_LOG_INFO("Drone " << m_droneId << " moved to position " << newPosition);
    }
}

Vector3D
DroneNode::GetPosition() const
{
    Ptr<MobilityModel> mobility = m_node->GetObject<MobilityModel>();
    if (mobility)
    {
        Vector pos = mobility->GetPosition();
        return Vector3D(pos.x, pos.y, pos.z);
    }
    return Vector3D(0, 0, 0);
}

std::vector<DroneNode::DetectedDrone>
DroneNode::GetNearbyDrones() const
{
    std::vector<DetectedDrone> nearbyDrones;
    
    for (const auto& pair : m_detectedDrones)
    {
        const DetectedDrone& drone = pair.second;
        // Only include drones with good enough signal
        if (drone.signalStrength > MIN_SIGNAL_STRENGTH && 
            drone.signalQuality > MIN_SIGNAL_QUALITY)
        {
            nearbyDrones.push_back(drone);
        }
    }
    
    return nearbyDrones;
}

const DroneNode::DetectedDrone*
DroneNode::GetStrongestSignalDrone() const
{
    const DetectedDrone* strongest = nullptr;
    double maxSignalStrength = MIN_SIGNAL_STRENGTH;
    
    for (const auto& pair : m_detectedDrones)
    {
        const DetectedDrone& drone = pair.second;
        if (drone.signalStrength > maxSignalStrength && drone.isConnected)
        {
            maxSignalStrength = drone.signalStrength;
            strongest = &drone;
        }
    }
    
    return strongest;
}

bool
DroneNode::CanCommunicateWith(uint16_t droneId) const
{
    auto it = m_detectedDrones.find(droneId);
    if (it != m_detectedDrones.end())
    {
        const DetectedDrone& drone = it->second;
        return drone.isConnected && 
               drone.signalStrength > MIN_SIGNAL_STRENGTH &&
               drone.signalQuality > MIN_SIGNAL_QUALITY;
    }
    return false;
}

bool
DroneNode::SendMessage(uint16_t targetDroneId, const std::string& message)
{
    NS_LOG_FUNCTION(this << targetDroneId << message);
    
    if (!CanCommunicateWith(targetDroneId))
    {
        NS_LOG_WARN("Cannot communicate with drone " << targetDroneId);
        return false;
    }
    
    // In a real implementation, this would send the actual message
    // For now, we just log it
    NS_LOG_INFO("Drone " << m_droneId << " sending message to drone " 
                << targetDroneId << ": " << message);
    
    return true;
}

void
DroneNode::OnRsrpMeasurement(uint16_t cellId, uint64_t imsi, uint16_t rnti, double rsrp, uint16_t bwpId)
{
    NS_LOG_FUNCTION(this << cellId << imsi << rnti << rsrp << bwpId);
    
    // Use cellId as drone ID (in a real system, you'd have a mapping)
    uint16_t detectedDroneId = cellId;
    
    // Don't detect ourselves
    if (detectedDroneId == m_droneId)
    {
        return;
    }
    
    // Update or create detection entry
    UpdateDetectedDrone(detectedDroneId, rsrp, -999.0); // SINR will be updated separately
    
    NS_LOG_DEBUG("Drone " << m_droneId << " detected drone " << detectedDroneId 
                 << " with RSRP " << rsrp << " dBm");
}

void
DroneNode::OnSinrMeasurement(uint16_t cellId, uint16_t rnti, double sinr, uint16_t bwpId)
{
    NS_LOG_FUNCTION(this << cellId << rnti << sinr << bwpId);
    
    uint16_t detectedDroneId = cellId;
    
    // Don't process our own signals
    if (detectedDroneId == m_droneId)
    {
        return;
    }
    
    // Update SINR for existing detection
    UpdateDetectedDrone(detectedDroneId, -999.0, sinr); // RSRP already set
    
    NS_LOG_DEBUG("Drone " << m_droneId << " measured SINR " << sinr 
                 << " dB from drone " << detectedDroneId);
}

void
DroneNode::UpdateDetectedDrone(uint16_t droneId, double rsrp, double sinr)
{
    NS_LOG_FUNCTION(this << droneId << rsrp << sinr);
    
    auto it = m_detectedDrones.find(droneId);
    bool isNewDrone = (it == m_detectedDrones.end());
    double oldQuality = 0.0;
    
    if (isNewDrone)
    {
        // Create new detection entry
        DetectedDrone newDrone;
        newDrone.droneId = droneId;
        newDrone.signalStrength = (rsrp > -999.0) ? rsrp : MIN_SIGNAL_STRENGTH;
        newDrone.signalQuality = (sinr > -999.0) ? sinr : MIN_SIGNAL_QUALITY;
        newDrone.lastUpdate = Simulator::Now();
        newDrone.position = Vector3D(0, 0, 0); // Unknown position
        newDrone.isConnected = (newDrone.signalStrength > MIN_SIGNAL_STRENGTH && 
                               newDrone.signalQuality > MIN_SIGNAL_QUALITY);
        
        m_detectedDrones[droneId] = newDrone;
        
        NS_LOG_INFO("Drone " << m_droneId << " detected new drone " << droneId);
        
        // Fire trace source for new drone detection
        m_newDroneDetected(this, droneId, newDrone.signalStrength);
    }
    else
    {
        // Update existing detection
        DetectedDrone& drone = it->second;
        oldQuality = drone.signalQuality;
        
        if (rsrp > -999.0)
        {
            drone.signalStrength = rsrp;
        }
        if (sinr > -999.0)
        {
            drone.signalQuality = sinr;
        }
        
        drone.lastUpdate = Simulator::Now();
        
        // Update connection status
        bool wasConnected = drone.isConnected;
        drone.isConnected = (drone.signalStrength > MIN_SIGNAL_STRENGTH && 
                           drone.signalQuality > MIN_SIGNAL_QUALITY);
        
        if (wasConnected != drone.isConnected)
        {
            NS_LOG_INFO("Drone " << m_droneId << " connection to drone " << droneId 
                       << (drone.isConnected ? " established" : " lost"));
        }
        
        // Fire trace source for quality change
        if (sinr > -999.0 && std::abs(oldQuality - drone.signalQuality) > 1.0)
        {
            m_signalQualityChanged(this, droneId, oldQuality, drone.signalQuality);
        }
    }
}

void
DroneNode::CleanupOldDetections()
{
    NS_LOG_FUNCTION(this);
    
    Time now = Simulator::Now();
    auto it = m_detectedDrones.begin();
    
    while (it != m_detectedDrones.end())
    {
        if (now - it->second.lastUpdate > m_detectionTimeout)
        {
            NS_LOG_INFO("Drone " << m_droneId << " removing stale detection of drone " 
                       << it->second.droneId);
            it = m_detectedDrones.erase(it);
        }
        else
        {
            ++it;
        }
    }
    
    // Schedule next cleanup
    ScheduleCleanup();
}

void
DroneNode::ScheduleCleanup()
{
    m_cleanupEvent = Simulator::Schedule(CLEANUP_INTERVAL, &DroneNode::CleanupOldDetections, this);
}

} // namespace ns3