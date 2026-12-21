#ifndef DEVICES_BTHOME_H
#define DEVICES_BTHOME_H

#include "device.h"

class BTHome : public DeviceObject
{

public:

    BTHome(const QString &address, const QString &name, QMap <QString, QVariant> &exposeOptions) : DeviceObject(address, name, exposeOptions), m_packetId(-1) { m_type = "bthome"; }

    enum class ObjectType
    {
        Unsigned,
        Signed,
        Binary,
        Button,
        Dimmer
    };

    bool parseData(const QString &uuid, const QByteArray &data) override;

private:

    qint16 m_packetId;

};

#endif
