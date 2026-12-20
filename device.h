#ifndef DEVICE_H
#define DEVICE_H

#define DEFAULT_ENDPOINT            0
#define STORE_DATABASE_DELAY        20
#define STORE_PROPERTIES_DELAY      1000
#define STORE_PROPERTIES_INTERVAL   60000

#include <QMetaEnum>
#include "endpoint.h"

class EndpointObject : public AbstractEndpointObject
{

public:

    EndpointObject(quint8 id, const Device &device) :
        AbstractEndpointObject(id, device) {}

    inline QMap <QString, QVariant> &properties(void) { return m_properties; }

private:

    QMap <QString, QVariant> m_properties;

};

class DeviceObject : public AbstractDeviceObject
{
    Q_OBJECT

public:

    DeviceObject(const QString &address, const QString &name) :
        AbstractDeviceObject(name.isEmpty() ? address : name), m_address(address), m_lastSeen(0) {}

    virtual bool parseData(const QString &uuid, const QByteArray &data) = 0;

    inline QString type(void) { return m_type; }
    inline QString address(void) { return m_address; }

    inline qint64 lastSeen(void) { return m_lastSeen; }
    inline void setLastSeen(qint64 value) { m_lastSeen = value; }
    inline void updateLastSeen(void) { m_lastSeen = QDateTime::currentSecsSinceEpoch(); }

protected:

    QString m_type, m_address;
    qint64 m_lastSeen;

signals:

    void deviceUpdated(DeviceObject *device);
    void endpointUpdated(DeviceObject *device);

};

class DeviceList : public QObject, public QMap <QString, Device>
{
    Q_OBJECT

public:

    enum class DeviceType
    {
        bthome
    };

    DeviceList(QSettings *config, QObject *parent);
    ~DeviceList(void);

    inline bool names(void) { return m_names; }

    inline bool permitJoin(void) { return m_permitJoin; }
    inline void setPermitJoin(bool value) { m_permitJoin = value; }

    void init(void);
    void storeDatabase(bool sync = false);
    void storeProperties(void);

    Device byName(const QString &name);

    Q_ENUM(DeviceType)

private:

    QTimer *m_databaseTimer, *m_propertiesTimer;

    QMetaEnum m_deviceTypes;
    QFile m_databaseFile, m_propertiesFile;
    qint64 m_propertiesTime;
    bool m_names, m_sync, m_permitJoin;

    QMap <QString, QVariant> m_exposeOptions;

    void unserializeDevices(const QJsonArray &devices);
    void unserializeProperties(const QJsonObject &properties);

    QJsonArray serializeDevices(void);
    QJsonObject serializeProperties(void);

private slots:

    void writeDatabase(void);
    void writeProperties(void);

};

inline QDebug operator << (QDebug debug, DeviceObject *device) { return debug << "device" << device->name(); }
inline QDebug operator << (QDebug debug, const Device &device) { return debug << "device" << device->name(); }

#endif
