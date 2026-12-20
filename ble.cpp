#include "ble.h"
#include "logger.h"

BLE::BLE(QSettings *config, QObject *parent) : QObject(parent), m_timer(new QTimer(this)), m_adapter(new Adapter(config, this)), m_devices(new DeviceList(config, parent)), m_events(QMetaEnum::fromType <Event> ())
{
    m_timeout = static_cast <quint16> (config->value("ble/join", 10).toInt());

    connect(m_timer, &QTimer::timeout, this, &BLE::timeout);

    m_timer->setSingleShot(true);
    m_devices->init();
}

BLE::~BLE(void)
{
    delete m_devices;
}

void BLE::setPermitJoin(bool enabled)
{
    if (m_devices->permitJoin() == enabled)
        return;

    logInfo << "Permit join" << (enabled ? "enabled" : "disabled");

    if (enabled && m_timeout)
        m_timer->start(m_timeout * 60000);
    else
        m_timer->stop();

    m_devices->setPermitJoin(enabled);
    m_devices->storeDatabase();
}

void BLE::togglePermitJoin(void)
{
    setPermitJoin(m_devices->permitJoin() ? false : true);
}

void BLE::updateDevice(const QString &deviceName, const QString &name, const QString &note, bool active, bool discovery, bool cloud)
{
    const Device &device = m_devices->byName(deviceName), &other = m_devices->byName(name);

    if (device.isNull())
        return;

    if (device != other && !other.isNull())
    {
        logWarning << device << "rename failed, name already in use";
        emit deviceEvent(device.data(), Event::nameDuplicate);
        return;
    }

    if (device->name() != name)
    {
        emit deviceEvent(device.data(), Event::aboutToRename);
        device->setName(name.isEmpty() ? device->address() : name);
    }

    if (device->active() != active)
    {
        device->setAvailability(active ? Availability::Unknown : Availability::Offline);
        device->setActive(active);
    }

    device->setNote(note);
    device->setDiscovery(discovery);
    device->setCloud(cloud);

    emit deviceEvent(device.data(), Event::updated);
    m_devices->storeDatabase(true);
}

void BLE::removeDevice(const QString &deviceName)
{
    const Device &device = m_devices->byName(deviceName);

    if (device.isNull())
        return;

    logInfo << device << "removed";
    emit deviceEvent(device.data(), Event::removed);

    m_devices->remove(device->address());
    m_devices->storeDatabase(true);
}

void BLE::getProperties(const QString &deviceName)
{
    const Device &device = m_devices->byName(deviceName);

    if (device.isNull() || !device->active())
        return;

    emit deviceUpdated(device.data());
}

void BLE::timeout(void)
{
    logInfo << "Permit join disabled by timeout";
    m_devices->setPermitJoin(false);
    m_devices->storeDatabase();
}
