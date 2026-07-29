#include "core/SerialTypes.h"

#include <cassert>

int main()
{
    PortSettings settings;
    assert(settings.baudRate == 115200);
    assert(settings.dataBits == QSerialPort::Data8);
    assert(settings.stopBits == QSerialPort::OneStop);
    assert(settings.parity == QSerialPort::NoParity);
    assert(settings.flowControl == QSerialPort::NoFlowControl);
    assert(settings.portName.isEmpty());

    return 0;
}

