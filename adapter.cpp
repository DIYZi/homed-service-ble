#include <QDBusInterface>
#include "adapter.h"
#include "logger.h"

Adapter::Adapter(QSettings *config, QObject *parent) : QObject(parent), m_bus(QDBusConnection::systemBus())
{
    m_path = QString("/org/bluez/%1").arg(config->value("ble/adapter", "hci0").toString());
    m_debug = config->value("ble/debug", false).toBool();

    m_bus.connect("org.bluez", "/", "org.freedesktop.DBus.ObjectManager", "InterfacesAdded", this, SLOT(interfacesAdded(QDBusMessage)));
    m_bus.connect("org.bluez", QString(), "org.freedesktop.DBus.Properties", "PropertiesChanged", this, SLOT(propertiesChanged(QDBusMessage)));

    startDiscovery();
}

void Adapter::startDiscovery(void)
{
    QDBusInterface interface("org.bluez", m_path, "org.bluez.Adapter1", m_bus);
    QDBusMessage reply;

    interface.call("SetDiscoveryFilter", PropertyList {{"Transport", QString("le")}, {"DuplicateData", true}});
    reply = interface.call("StartDiscovery");

    if (reply.type() == QDBusMessage::ErrorMessage)
    {
        if (reply.errorName() != "org.bluez.Error.InProgress")
            logWarning << "Adapter" << m_path << "discovery start failed:" << reply.errorMessage();

        return;
    }

    logInfo << "Adapter" << m_path << "discovery started";
}

void Adapter::parseProperties(const QString &path, const PropertyList &properties)
{
    PropertyList serviceData = qdbus_cast <PropertyList> (properties.value("ServiceData"));
    QString address;
    qint16 rssi;

    if (!path.startsWith(QString("%1/").arg(m_path)) || serviceData.isEmpty())
        return;

    address = path.mid(path.lastIndexOf('/') + 5).replace('_', ':').toLower();
    rssi = static_cast <qint16> (properties.value("RSSI").toInt());

    for (auto it = serviceData.begin(); it != serviceData.end(); it++)
    {
        QByteArray data = it.value().toByteArray();
        logDebug(m_debug) << "Device" << address << "service data" << it.key() << "received:" << data.toHex(':');
        emit dataReceived(address, it.key(), data, rssi);
    }
}

void Adapter::interfacesAdded(const QDBusMessage &message)
{
    QString path = message.arguments().value(0).value <QDBusObjectPath> ().path();
    InterfaceList interfaces = qdbus_cast <InterfaceList> (message.arguments().value(1));

    if (path == m_path && interfaces.contains("org.bluez.Adapter1"))
    {
        startDiscovery();
        return;
    }

    parseProperties(path, interfaces.value("org.bluez.Device1"));
}

void Adapter::propertiesChanged(const QDBusMessage &message)
{
    QString name = message.arguments().value(0).toString();
    PropertyList properties = qdbus_cast <PropertyList> (message.arguments().value(1));

    if (name == "org.bluez.Adapter1" && message.path() == m_path && properties.value("Powered").toBool())
    {
        startDiscovery();
        return;
    }

    if (name != "org.bluez.Device1")
        return;

    parseProperties(message.path(), properties);
}
