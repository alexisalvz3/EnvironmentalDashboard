#include <iostream>
#include <fstream>
#include <string>
#include <format>
#include <limits>
#include "../include/CircularBuffer.hpp"
#include "../include/SensorProcessor.hpp"

int main()
{
    // 1. Initialize our different "Dashboard" streams
    // <Type, BufferSize>(Upper, Lower, Critical)
    SensorProcessor<float, 10> tempMonitor(30.0f, 22.0f, 100.0f);
    SensorProcessor<float, 10> humidityMonitor(60.0f, 30.0f, 95.0f);
    SensorProcessor<int, 5> pressureMonitor(1020, 980, 1100);

    // 2. Simulate reading from the BME280
    float mockTemp = 25.5f;
    float mockHumid = 45.0f;
    int mockPressure = 1013;

    // 3. Update all sensors
    // tempMonitor.update(mockTemp);
    // humidityMonitor.update(mockHumid);
    // pressureMonitor.update(mockPressure);

    // Instead of just +2.0, we will check the state of the tempMonitor.
    float temp = 20.0f;
    for (int min = 0; min < 50; ++min)
    {
        // if tempMonitor.getState() is OK, the temp goes UP (simulating the sun heating the room).
        if (tempMonitor.isOK())
        {
            tempMonitor.update(temp);
            temp += 2;
        }
        // If tempMonitor.getState() is WARNING, the temp goes DOWN (simulating the AC actually working).
        else if (tempMonitor.isWarning())
        {
            tempMonitor.update(temp);
            temp -= 2;
        }
    }

    return 0;
}

// 4. Logs the results to a second file called system_log.txt.

/*

    std::cout << "--- Starting AC Simulation ---" << std::endl;

    // Simulate temperature rising from 70 to 80
    for (float t = 70.0f; t <= 80.0f; t += 0.5f)
    {
        std::cout << "Sensor reading: " << t << "F" << std::endl;
        myAC.update(t);
    }

    // Simulate temperature falling from 80 to 70
    // Simulate temperature falling further to "clear" the buffer
    for (float t = 80.0f; t >= 65.0f; t -= 0.5f)
    { // Lowered to 65
        std::cout << "Sensor reading: " << t << "F" << std::endl;
        myAC.update(t);
    }

    myAC.update(105.0f);
    myAC.update(70.0f);
    myAC.resetSystem();
    myAC.update(70.0f);
*/
