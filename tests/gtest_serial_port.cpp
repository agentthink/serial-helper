#include "core/SerialTypes.h"

#include <gtest/gtest.h>

TEST(SerialTypesTest, PortSettingsDefaultsMatchApplicationDefaults)
{
    PortSettings settings;

    EXPECT_EQ(settings.baudRate, 115200);
    EXPECT_EQ(settings.dataBits, QSerialPort::Data8);
    EXPECT_EQ(settings.stopBits, QSerialPort::OneStop);
    EXPECT_EQ(settings.parity, QSerialPort::NoParity);
    EXPECT_EQ(settings.flowControl, QSerialPort::NoFlowControl);
    EXPECT_TRUE(settings.portName.isEmpty());
}
