#ifndef DEVICES_BTHOME_H
#define DEVICES_BTHOME_H

#define BTHOME_UUID     "0000fcd2-0000-1000-8000-00805f9b34fb"

#include "device.h"

class BTHome : public DeviceObject
{

public:

    BTHome(const QString &address, const QString &name) : DeviceObject(address, name) { m_type = "bthome"; }
    bool parseData(const QString &uuid, const QByteArray &data) override;

};

#endif
