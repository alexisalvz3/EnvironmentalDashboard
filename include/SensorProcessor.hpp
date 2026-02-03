#include "CircularBuffer.hpp"
#include <iostream>
#include <ostream>
#include <format>
#include <fstream>
#include <sstream>

template <typename T, size_t N>
class SensorProcessor
{
    // 1. Ensure the buffer isn't empty
    static_assert(N > 0, "SensorProcessor must have a buffer size greater than 0!");
    // 2. Ensure we only use numeric types (prevents from someone using a string)
    static_assert(std::is_arithmetic<T>::value, "SensorProcessor only works with numbers!");

private:
    EmbeddedProject::CircularBuffer<T, N> tempSensor;
    SystemState currentState = SystemState::OK;

    const T UPPER_THRESHOLD;
    const T LOWER_THRESHOLD;
    const T CRITICAL_THRESHOLD;

public:
    // Using an enum class for type-safe states
    enum class SystemState
    {
        OK,
        WARNING,
        CRITICAL
    };
    SensorProcessor(T upper, T lower, T critical)
        : UPPER_THRESHOLD(upper), LOWER_THRESHOLD(lower), CRITICAL_THRESHOLD(critical) {}

    void resetSystem()
    {
        if (currentState == SystemState::CRITICAL)
        {
            std::cout << "User reset the system. Returning to OK..." << std::endl;
            // resetting buffer after CRITICAL spike to not mess up average
            tempSensor.clear();
            currentState = SystemState::OK;
        }
    }

    void update(T newReading, std::ostream &logStream = std::cout, int minuteCount = 0)
    {
        // HIGH PRIORITY CHECK: Raw Reading (ignore the buffer)
        if (newReading > CRITICAL_THRESHOLD)
        {
            if (currentState != SystemState::CRITICAL)
            {
                currentState = SystemState::CRITICAL;
            }
        }
        // 2. If we are in CRITICAL (old or new), LOCK the system
        if (currentState == SystemState::CRITICAL)
        {
            logStream << "!!! SYSTEM LOCKED: CRITICAL STATE !!!" << std::endl;
            return;
        }
        // 1. Push new reading to our buffer
        tempSensor.push(newReading);
        // 2. Get smoothed Average of our buffer
        std::optional<float> currentAvgTemp = tempSensor.getAverage();
        // Create a formatted string (use ostringstream for portability)
        std::ostringstream oss;
        oss << "Minute " << minuteCount << " | Sensor: " << newReading << " | Avg: " << (currentAvgTemp.has_value() ? currentAvgTemp.value() : 0.0f) << " C\n";
        std::string iteration = oss.str();
        logStream << iteration;

        // unwrapping avgtemp because its optional and may return a null value
        // only perform logic if we have actual data
        if (currentAvgTemp.has_value())
        {
            float avg = *currentAvgTemp;

            switch (currentState)
            {
            case SystemState::OK:
                if (avg > UPPER_THRESHOLD)
                {
                    currentState = SystemState::WARNING;
                    logStream << "[OK -> WARNING] Current Avg: " << (currentAvgTemp.has_value() ? currentAvgTemp.value() : 0.0f) << "F. Turning AC ON." << std::endl;
                }
                break;

            case SystemState::WARNING:
                if (avg < LOWER_THRESHOLD)
                {
                    currentState = SystemState::OK;
                    logStream << "[WARNING -> OK] Current Avg: " << (currentAvgTemp.has_value() ? currentAvgTemp.value() : 0.0f) << "F. Room cooled. Turning AC OFF." << std::endl;
                }
                break;
            }
        }
    }

    SystemState getState()
    {
        return SensorProcessor::currentState;
    }

    std::optional<float> getAverage() const { return tempSensor.getAverage(); }
};