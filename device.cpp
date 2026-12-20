#include "controller.h"
#include "device.h"
#include "expose.h"
#include "logger.h"

DeviceList::DeviceList(QSettings *config, QObject *parent) : QObject(parent), m_databaseTimer(new QTimer(this)), m_propertiesTimer(new QTimer(this)), m_propertiesTime(0), m_sync(false), m_permitJoin(false)
{
    QFile file(config->value("device/expose", reinterpret_cast <HOMEd*> (parent)->basePath().append("share/homed-common/expose.json")).toString());

    ExposeObject::registerMetaTypes();

    m_databaseFile.setFileName(config->value("device/database", "/opt/homed-ble/database.json").toString());
    m_propertiesFile.setFileName(config->value("device/properties", "/opt/homed-ble/properties.json").toString());

    m_names = config->value("mqtt/names", false).toBool();

    if (file.open(QFile::ReadOnly))
    {
        m_exposeOptions = QJsonDocument::fromJson(file.readAll()).object().toVariantMap();
        file.close();
    }

    connect(m_databaseTimer, &QTimer::timeout, this, &DeviceList::writeDatabase);
    connect(m_propertiesTimer, &QTimer::timeout, this, &DeviceList::writeProperties);

    m_databaseTimer->setSingleShot(true);
    m_propertiesTimer->setSingleShot(true);
}

DeviceList::~DeviceList(void)
{
    m_sync = true;

    writeDatabase();
    writeProperties();
}

void DeviceList::init(void)
{
    QJsonObject json;

    if (!m_databaseFile.open(QFile::ReadOnly))
        return;

    json = QJsonDocument::fromJson(m_databaseFile.readAll()).object();
    unserializeDevices(json.value("devices").toArray());
    m_databaseFile.close();

    if (!m_propertiesFile.open(QFile::ReadOnly))
        return;

    unserializeProperties(QJsonDocument::fromJson(m_propertiesFile.readAll()).object());
    m_propertiesFile.close();
}

void DeviceList::storeDatabase(bool sync)
{
    if (sync)
        m_sync = true;

    m_databaseTimer->start(STORE_DATABASE_DELAY);
}

void DeviceList::storeProperties(void)
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_propertiesTimer->start(m_propertiesTime + STORE_PROPERTIES_INTERVAL > now ? m_propertiesTime + STORE_PROPERTIES_INTERVAL - now : STORE_PROPERTIES_DELAY);
}

Device DeviceList::byName(const QString &name)
{
    for (auto it = begin(); it != end(); it++)
        if (it.value()->name() == name)
            return it.value();

    return value(name);
}

void DeviceList::unserializeDevices(const QJsonArray &devices)
{
    for (auto it = devices.begin(); it != devices.end(); it++)
    {
        QJsonObject json = it->toObject();
        QString address = json.value("address").toString();
        Device device;
        Endpoint endpoint;

        if (address.isEmpty() || !byName(address).isNull())
            continue;

        device = Device(new DeviceObject(address, mqttSafe(json.value("name").toString())));
        endpoint = Endpoint(new EndpointObject(DEFAULT_ENDPOINT, device));

        device->setLastSeen(json.value("lastSeen").toInt());
        device->setNote(json.value("note").toString());
        device->setActive(json.value("active").toBool());
        device->setDiscovery(json.value("discovery").toBool());
        device->setCloud(json.value("cloud").toBool());
        device->endpoints().insert(endpoint->id(), endpoint);

        insert(address, device);
    }

    if (!count())
        return;

    logInfo << count() << "devices loaded";
}

void DeviceList::unserializeProperties(const QJsonObject &properties)
{
    bool check = false;

    for (auto it = begin(); it != end(); it++)
    {
        if (!properties.contains(it.key()))
            continue;

        it.value()->endpoints().value(DEFAULT_ENDPOINT)->properties() = properties.value(it.key()).toObject().toVariantMap();
        check = true;
    }

    if (!check)
        return;

    logInfo << "Properties restored";
}

QJsonArray DeviceList::serializeDevices(void)
{
    QJsonArray array;

    for (auto it = begin(); it != end(); it++)
    {
        const Device &device = it.value();
        QJsonObject json = {{"address", device->address()}};

        if (device->name() != device->address())
            json.insert("name", device->name());

        if (device->lastSeen())
            json.insert("lastSeen", device->lastSeen());

        if (!device->note().isEmpty())
            json.insert("note", device->note());

        json.insert("active", device->active());
        json.insert("discovery", device->discovery());
        json.insert("cloud", device->cloud());

        array.append(json);
    }

    return array;
}

QJsonObject DeviceList::serializeProperties(void)
{
    QJsonObject json;

    for (auto it = begin(); it != end(); it++)
    {
        const Endpoint &endpoint = it.value()->endpoints().value(DEFAULT_ENDPOINT);

        if (endpoint->properties().isEmpty())
            continue;

        json.insert(it.key(), QJsonObject::fromVariantMap(endpoint->properties()));
    }

    return json;
}

void DeviceList::writeDatabase(void)
{
    HOMEd *homed = reinterpret_cast <HOMEd*> (parent());
    QJsonObject json = {{"devices", serializeDevices()}, {"names", m_names}, {"permitJoin", m_permitJoin}, {"timestamp", QDateTime::currentSecsSinceEpoch()}, {"version", SERVICE_VERSION}};

    homed->mqttPublishStatus(json);

    if (!m_sync)
        return;

    json.remove("names");
    json.remove("permitJoin");
    m_sync = false;

    if (homed->writeFile(m_databaseFile, QJsonDocument(json).toJson(QJsonDocument::Compact)))
        return;

    logWarning << "Database not stored";
}

void DeviceList::writeProperties(void)
{
    QJsonObject json = serializeProperties();

    if (reinterpret_cast <HOMEd*> (parent())->writeFile(m_propertiesFile, QJsonDocument(json).toJson(QJsonDocument::Compact)))
    {
        m_propertiesTime = QDateTime::currentMSecsSinceEpoch();
        return;
    }

    logWarning << "Properties not stored";
}
