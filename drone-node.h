#ifndef DRONE_NODE_H
#define DRONE_NODE_H

#include "ns3/object.h"
#include "ns3/node.h"
#include "ns3/mobility-model.h"
#include "ns3/nr-ue-phy.h"
#include "ns3/nr-ue-net-device.h"
#include "ns3/vector.h"
#include "ns3/traced-callback.h"
#include <map>
#include <vector>

namespace ns3 {

/**
 * \brief A drone node that can communicate with other drones using NR technology
 * 
 * This class simplifies drone-to-drone communication by wrapping NR UE PHY
 * functionality and providing easy-to-use methods for signal monitoring,
 * power control, and communication management.
 */
class DroneNode : public Object
{
public:
    /**
     * \brief Get the type ID
     * \return the object TypeId
     */
    static TypeId GetTypeId();

    /**
     * \brief Constructor
     */
    DroneNode();

    /**
     * \brief Destructor
     */
    virtual ~DroneNode();

    /**
     * \brief Structure to hold information about detected drones
     */
    struct DetectedDrone
    {
        uint16_t droneId;           ///< Drone identifier
        double signalStrength;      ///< RSRP in dBm
        double signalQuality;       ///< SINR in dB
        Time lastUpdate;            ///< Last time we heard from this drone
        Vector3D position;          ///< Last known position
        bool isConnected;           ///< Whether we can communicate with this drone
    };

    /**
     * \brief Initialize the drone with NS-3 node and position
     * \param node The NS-3 node object
     * \param position Initial position of the drone
     * \param droneId Unique identifier for this drone
     */
    void Initialize(Ptr<Node> node, Vector3D position, uint16_t droneId);

    /**
     * \brief Set transmission power for the drone's radio
     * \param powerDbm Transmission power in dBm
     */
    void SetTransmissionPower(double powerDbm);

    /**
     * \brief Get current transmission power
     * \return Transmission power in dBm
     */
    double GetTransmissionPower() const;

    /**
     * \brief Move the drone to a new position
     * \param newPosition New 3D position
     */
    void MoveTo(Vector3D newPosition);

    /**
     * \brief Get current position of the drone
     * \return Current 3D position
     */
    Vector3D GetPosition() const;

    /**
     * \brief Get list of detected nearby drones
     * \return Vector of detected drone information
     */
    std::vector<DetectedDrone> GetNearbyDrones() const;

    /**
     * \brief Get the strongest signal drone
     * \return Pointer to detected drone info, or nullptr if none found
     */
    const DetectedDrone* GetStrongestSignalDrone() const;

    /**
     * \brief Check if we can communicate with a specific drone
     * \param droneId Target drone ID
     * \return True if communication is possible
     */
    bool CanCommunicateWith(uint16_t droneId) const;

    /**
     * \brief Send a message to another drone
     * \param targetDroneId Target drone ID
     * \param message Message to send
     * \return True if message was sent successfully
     */
    bool SendMessage(uint16_t targetDroneId, const std::string& message);

    /**
     * \brief Get drone ID
     * \return This drone's unique ID
     */
    uint16_t GetDroneId() const { return m_droneId; }

    /**
     * \brief Callback for when a new drone is detected
     */
    typedef void (*NewDroneDetectedCallback)(Ptr<DroneNode> drone, uint16_t detectedDroneId, double signalStrength);

    /**
     * \brief Callback for when signal quality changes
     */
    typedef void (*SignalQualityChangedCallback)(Ptr<DroneNode> drone, uint16_t targetDroneId, double oldQuality, double newQuality);

private:
    /**
     * \brief Callback for RSRP measurements from NR PHY
     */
    void OnRsrpMeasurement(uint16_t cellId, uint64_t imsi, uint16_t rnti, double rsrp, uint16_t bwpId);

    /**
     * \brief Callback for SINR measurements from NR PHY
     */
    void OnSinrMeasurement(uint16_t cellId, uint16_t rnti, double sinr, uint16_t bwpId);

    /**
     * \brief Update detected drone information
     */
    void UpdateDetectedDrone(uint16_t droneId, double rsrp, double sinr);

    /**
     * \brief Clean up old drone detections
     */
    void CleanupOldDetections();

    /**
     * \brief Schedule periodic cleanup
     */
    void ScheduleCleanup();

    // Member variables
    Ptr<Node> m_node;                           ///< NS-3 node object
    Ptr<NrUePhy> m_nrPhy;                      ///< NR UE PHY layer
    Ptr<NrUeNetDevice> m_netDevice;            ///< NR UE net device
    uint16_t m_droneId;                        ///< Unique drone identifier
    double m_transmissionPower;                ///< Current transmission power
    
    std::map<uint16_t, DetectedDrone> m_detectedDrones;  ///< Map of detected drones
    Time m_detectionTimeout;                   ///< Timeout for drone detections
    EventId m_cleanupEvent;                    ///< Cleanup event scheduler

    // Trace sources
    TracedCallback<Ptr<DroneNode>, uint16_t, double> m_newDroneDetected;
    TracedCallback<Ptr<DroneNode>, uint16_t, double, double> m_signalQualityChanged;

    // Constants
    static const double MIN_SIGNAL_STRENGTH;   ///< Minimum signal strength for communication
    static const double MIN_SIGNAL_QUALITY;    ///< Minimum signal quality for communication
    static const Time CLEANUP_INTERVAL;        ///< How often to clean up old detections
};

} // namespace ns3

#endif // DRONE_NODE_H