#ifndef CONTROLLER_H
#define CONTROLLER_H

#define SERVICE_VERSION                 "1.0.0"
#define AVAILABILITY_TIMEOUT            3600
#define UPDATE_DEVICE_DATA_INTERVAL     5000
#define UPDATE_PROPERTIES_DELAY         1000

#include "ble.h"
#include "homed.h"

class Controller : public HOMEd
{
    Q_OBJECT

public:

    enum class Command
    {
        restartService,
        setPermitJoin,
        togglePermitJoin,
        updateDevice,
        removeDevice,
        getProperties
    };

    Controller(const QString &configFile);

    Q_ENUM(Command)

private:

    QTimer *m_deviceDataTimer, *m_propertiesTimer;
    BLE *m_ble;

    QMetaEnum m_commands;
    QString m_haPrefix, m_haStatus;
    bool m_haEnabled, m_haUpdate;

    QMap <QString, qint64> m_lastSeen;

    void publishExposes(DeviceObject *device, bool remove = false);
    void publishProperties(DeviceObject *device);

public slots:

    void quit(void) override;

private slots:

    void mqttConnected(void) override;
    void mqttReceived(const QByteArray &message, const QMqttTopicName &topic) override;

    void updateDeviceData(void);
    void updateProperties(void);

    void deviceEvent(DeviceObject *device, BLE::Event event);
    void deviceUpdated(DeviceObject *device);
    void endpointUpdated(DeviceObject *device);

};

#endif
