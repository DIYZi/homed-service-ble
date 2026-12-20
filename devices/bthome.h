#ifndef DEVICES_BTHOME_H
#define DEVICES_BTHOME_H

#include "device.h"

class BTHome : public DeviceObject
{

public:

    BTHome(const QString &address, const QString &name, QMap <QString, QVariant> &exposeOptions) : DeviceObject(address, name, exposeOptions) { m_type = "bthome"; }
    bool parseData(const QString &uuid, const QByteArray &data) override;

};

#endif
