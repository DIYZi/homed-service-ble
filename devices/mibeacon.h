#ifndef DEVICES_MIBEACON_H
#define DEVICES_MIBEACON_H

#include "device.h"

class MiBeacon : public DeviceObject
{

public:

    MiBeacon(const QString &address, const QString &name, QMap <QString, QVariant> &exposeOptions, const QByteArray &key);

    bool parseData(const QString &uuid, const QByteArray &data) override;

private:

    QByteArray m_key, m_mac, m_nonceMac;

};

#endif
