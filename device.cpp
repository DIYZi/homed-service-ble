#include "devices/bthome.h"
#include "devices/miscale.h"
#include "devices/mibeacon.h"
#include "controller.h"
#include "device.h"
#include "expose.h"
#include "logger.h"

bool DeviceObject::addExpose(const QString &exposeName)
{
    const Endpoint &endpoint = m_endpoints.value(DEFAULT_ENDPOINT);
    int index = 0;
    bool check;

    while (index < endpoint->exposes().count() - 1 && endpoint->exposes().at(index)->name() < exposeName)
        index++;

    check = endpoint->exposes().at(index)->name() != exposeName;

    if (check)
    {
        QString itemName = exposeName.split('_').value(0);
        QMap <QString, QVariant> option = m_exposeOptions.value(itemName).toMap();
        Expose expose;
        int type;

        if (!option.isEmpty())
            m_options.insert(exposeName, option);

        type = QMetaType::type(QString(ExposeObject::special().contains(itemName) ? itemName : option.value("type").toString()).append("Expose").toUtf8());

        expose = Expose(type ? reinterpret_cast <ExposeObject*> (QMetaType::create(type)) : new ExposeObject(exposeName));
        expose->setName(exposeName);
        expose->setParent(endpoint.data());

        endpoint->exposes().insert(index, expose);
    }

    return check;
}

DeviceList::DeviceList(QSettings *config, QObject *parent) : QObject(parent), m_databaseTimer(new QTimer(this)), m_propertiesTimer(new QTimer(this)), m_config(config), m_deviceTypes(QMetaEnum::fromType <DeviceType> ()), m_propertiesTime(0), m_sync(false), m_permitJoin(false)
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

    if (!m_exposeOptions.contains("impedance"))
    {
        QMap <QString, QVariant> option;
        option.insert("type", "sensor");
        option.insert("unit", QString::fromUtf8("Ω"));
        option.insert("state", "measurement");
        m_exposeOptions.insert("impedance", option);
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

Device DeviceList::create(DeviceType type, const QString &address, const QString &name)
{
    Device device;

    switch (type)
    {
        case DeviceType::bthome: device = Device(new BTHome(address, name, m_exposeOptions)); break;
        case DeviceType::miscale: device = Device(new MiScale(address, name, m_exposeOptions)); break;

        case DeviceType::mibeacon:
        {
            QString raw = m_config->value(QString("mibeacon/%1").arg(address.toLower())).toString(), value = raw.toLower(), hex;
            QByteArray key;
            int bindPos = value.indexOf("bind");

            // Accept plain 16-byte hex (with optional separators) or pasted Mi Home text
            // like "Mi Token: ... / Mi Bind Key: ..."; only Bind Key is used for MiBeacon.
            if (bindPos >= 0)
            {
                int colon = value.indexOf(':', bindPos);
                QString part = colon >= 0 ? value.mid(colon + 1) : value.mid(bindPos);

                for (const QChar &c : part)
                {
                    if (c.isDigit() || (c >= 'a' && c <= 'f'))
                    {
                        hex.append(c);

                        if (hex.length() == 32)
                            break;
                    }
                }
            }
            else
            {
                for (const QChar &c : value)
                    if (c.isDigit() || (c >= 'a' && c <= 'f'))
                        hex.append(c);
            }

            if (hex.length() >= 32)
                key = QByteArray::fromHex(hex.left(32).toLatin1());

            device = Device(new MiBeacon(address, name, m_exposeOptions, key));
            break;
        }

        default: break;
    }

    if (!device.isNull())
    {
        Endpoint endpoint(new EndpointObject(DEFAULT_ENDPOINT, device));
        Expose rssi(new SensorObject("rssi"));

        rssi->setParent(endpoint.data());
        endpoint->exposes().append(rssi);

        device->endpoints().insert(endpoint->id(), endpoint);
        device->options().insert("rssi", QMap <QString, QVariant> {{"type", "sensor"}, {"class", "signal_strength"}, {"state", "measurement"}, {"unit", "dBm"}});
    }

    return device;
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
    bool migrated = false;

    for (auto it = devices.begin(); it != devices.end(); it++)
    {
        QJsonObject json = it->toObject();
        QJsonArray exposes = json.value("exposes").toArray();
        QString address = json.value("address").toString(), name = mqttSafe(json.value("name").toString()), typeName = json.value("type").toString();
        Device device;

        if (address.isEmpty() || !byName(address).isNull())
            continue;

        int typeIndex = m_deviceTypes.keyToValue(typeName.toUtf8().constData());
        DeviceType deviceType = DeviceType::mibeacon;

        if (typeIndex >= 0)
            deviceType = static_cast <DeviceType> (typeIndex);
        else if (typeName.startsWith("XMTZC"))
            deviceType = DeviceType::miscale;

        device = create(deviceType, address, name);

        if (!device.isNull())
        {
            if (typeIndex < 0 && !typeName.isEmpty())
            {
                device->setType(typeName);
                device->setDescription(typeName);
            }

            if (!typeName.isEmpty() && typeName != device->type())
                migrated = true;

            device->setNote(json.value("note").toString());
            device->setActive(json.value("active").toBool());
            device->setDiscovery(json.value("discovery").toBool());
            device->setCloud(json.value("cloud").toBool());
            device->setLastSeen(json.value("lastSeen").toInt());
            device->setRssi(static_cast <qint16> (json.value("rssi").toInt()));
            device->setPassive(json.value("passive").toBool());

            for (auto it = exposes.begin(); it != exposes.end(); it++)
                device->addExpose(it->toString());

            insert(address, device);
        }
    }

    if (!count())
        return;

    if (migrated)
        storeDatabase(true);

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
        const Endpoint &endpoint = device->endpoints().value(DEFAULT_ENDPOINT);
        QJsonObject json = {{"address", device->address()}, {"type", device->type()}};
        QJsonArray exposes;

        for (int i = 0; i < endpoint->exposes().count(); i++)
        {
            const Expose &expose = endpoint->exposes().at(i);

            if (expose->name() == "rssi")
                continue;

            exposes.append(expose->name());
        }

        json.insert("active", device->active());
        json.insert("discovery", device->discovery());
        json.insert("cloud", device->cloud());

        if (device->lastSeen())
            json.insert("lastSeen", device->lastSeen());

        if (device->rssi())
            json.insert("rssi", device->rssi());

        if (device->passive())
            json.insert("passive", true);

        if (device->name() != device->address())
            json.insert("name", device->name());

        if (!device->note().isEmpty())
            json.insert("note", device->note());

        if (!exposes.isEmpty())
            json.insert("exposes", exposes);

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
