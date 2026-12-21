#ifndef DEVICES_MISCALE_H
#define DEVICES_MISCALE_H

#include "device.h"

class MiScale : public DeviceObject
{

public:

    MiScale(const QString &address, const QString &name, QMap <QString, QVariant> &exposeOptions) : DeviceObject(address, name, exposeOptions) { m_type = "XMTZC04HM"; m_passive = true; setDescription(m_type); }
    bool parseData(const QString &uuid, const QByteArray &data) override;

};

#endif
