#include "CircularBuffer.hpp"
#include <iostream>
#include <format>

template <typename T, size_t N>
class SensorProcessor
{

    // 1. Ensure the buffer isn't empty
    static_assert(N > 0, "SensorProcessor must have a buffer size greater than 0!");
    // 2. Ensure we only use numeric types (prevents from someone using a string)
    static_assert(std::is_arithmetic<T>::value, "SensorProcessor only works with numbers!");

    // Using an enum class for type-safe states
    enum class SystemState
    {
        OK,
        WARNING,
        CRITICAL
    };

private:
    EmbeddedProject::CircularBuffer<T, N> tempSensor;
    SystemState currentState = SystemState::OK;

    const T UPPER_THRESHOLD;
    const T LOWER_THRESHOLD;
    const T CRITICAL_THRESHOLD;

public:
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

    SystemState update(T newReading)
    {

        // HIGH PRIORITY CHECK: Raw Reading (ignore the buffer)
        if (newReading > CRITICAL_THRESHOLD)
        {
            if (currentState != SystemState::CRITICAL)
            {
                currentState = SystemState::CRITICAL;
                return currentState;
            }
        }
        // 2. If we are in CRITICAL (old or new), LOCK the system
        if (currentState == SystemState::CRITICAL)
        {
            return currentState;
        }
        // 1. Push new reading to our buffer
        tempSensor.push(newReading);
        // 2. Get smoothed Average of our buffer
        std::optional<float> currentAvgTemp = tempSensor.getAverage();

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
                    return currentState;
                }
                break;

            case SystemState::WARNING:
                if (avg < LOWER_THRESHOLD)
                {
                    currentState = SystemState::OK;
                    return currentState;
                }
                break;
            case SystemState::CRITICAL:
                // Handled by early return at top of function
                break;
            }
        }
        return currentState;
    }

    bool isOK() const { return currentState == SystemState::OK; }
    bool isWarning() const { return currentState == SystemState::WARNING; }
    bool isCritical() const { return currentState == SystemState::CRITICAL; }

    std::optional<float> getAverage() const { return tempSensor.getAverage(); }
};