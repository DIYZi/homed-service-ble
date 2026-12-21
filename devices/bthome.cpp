// TODO: !!! THIS PARSER IS WRITTEN VERY POORLY, IT WAS NEVER REVIEWED AND MUST BE REWRITTEN !!!

#include "bthome.h"
#include "expose.h"

struct objectStruct
{
    BTHome::ObjectType type;
    quint8 size;
    double divider = 1;
};

static const QMap <quint8, objectStruct> objectList =
{
    {0x00, {BTHome::ObjectType::Unsigned, 1}},           // packet id
    {0x01, {BTHome::ObjectType::Unsigned, 1}},           // battery
    {0x02, {BTHome::ObjectType::Signed,   2, 100}},      // temperature
    {0x03, {BTHome::ObjectType::Unsigned, 2, 100}},      // humidity
    {0x04, {BTHome::ObjectType::Unsigned, 3, 1000}},     // pressure
    {0x05, {BTHome::ObjectType::Unsigned, 3, 100}},      // illuminance
    {0x06, {BTHome::ObjectType::Unsigned, 2, 100}},      // mass (kg)
    {0x07, {BTHome::ObjectType::Unsigned, 2, 100}},      // mass (lb)
    {0x08, {BTHome::ObjectType::Signed,   2, 100}},      // dewpoint
    {0x09, {BTHome::ObjectType::Unsigned, 1}},           // count
    {0x0A, {BTHome::ObjectType::Unsigned, 3, 1000}},     // energy
    {0x0B, {BTHome::ObjectType::Unsigned, 3, 100}},      // power
    {0x0C, {BTHome::ObjectType::Unsigned, 2, 1000}},     // voltage
    {0x0D, {BTHome::ObjectType::Unsigned, 2}},           // pm2.5
    {0x0E, {BTHome::ObjectType::Unsigned, 2}},           // pm10
    {0x0F, {BTHome::ObjectType::Binary,   1}},           // generic boolean
    {0x10, {BTHome::ObjectType::Binary,   1}},           // power
    {0x11, {BTHome::ObjectType::Binary,   1}},           // opening
    {0x12, {BTHome::ObjectType::Unsigned, 2}},           // co2
    {0x13, {BTHome::ObjectType::Unsigned, 2}},           // tvoc
    {0x14, {BTHome::ObjectType::Unsigned, 2, 100}},      // moisture
    {0x15, {BTHome::ObjectType::Binary,   1}},           // battery
    {0x16, {BTHome::ObjectType::Binary,   1}},           // battery charging
    {0x17, {BTHome::ObjectType::Binary,   1}},           // carbon monoxide
    {0x18, {BTHome::ObjectType::Binary,   1}},           // cold
    {0x19, {BTHome::ObjectType::Binary,   1}},           // connectivity
    {0x1A, {BTHome::ObjectType::Binary,   1}},           // door
    {0x1B, {BTHome::ObjectType::Binary,   1}},           // garage door
    {0x1C, {BTHome::ObjectType::Binary,   1}},           // gas
    {0x1D, {BTHome::ObjectType::Binary,   1}},           // heat
    {0x1E, {BTHome::ObjectType::Binary,   1}},           // light
    {0x1F, {BTHome::ObjectType::Binary,   1}},           // lock
    {0x20, {BTHome::ObjectType::Binary,   1}},           // moisture
    {0x21, {BTHome::ObjectType::Binary,   1}},           // motion
    {0x22, {BTHome::ObjectType::Binary,   1}},           // moving
    {0x23, {BTHome::ObjectType::Binary,   1}},           // occupancy
    {0x24, {BTHome::ObjectType::Binary,   1}},           // plug
    {0x25, {BTHome::ObjectType::Binary,   1}},           // presence
    {0x26, {BTHome::ObjectType::Binary,   1}},           // problem
    {0x27, {BTHome::ObjectType::Binary,   1}},           // running
    {0x28, {BTHome::ObjectType::Binary,   1}},           // safety
    {0x29, {BTHome::ObjectType::Binary,   1}},           // smoke
    {0x2A, {BTHome::ObjectType::Binary,   1}},           // sound
    {0x2B, {BTHome::ObjectType::Binary,   1}},           // tamper
    {0x2C, {BTHome::ObjectType::Binary,   1}},           // vibration
    {0x2D, {BTHome::ObjectType::Binary,   1}},           // window
    {0x2E, {BTHome::ObjectType::Unsigned, 1}},           // humidity
    {0x2F, {BTHome::ObjectType::Unsigned, 1}},           // moisture
    {0x3A, {BTHome::ObjectType::Button,   1}},           // button
    {0x3C, {BTHome::ObjectType::Dimmer,   2}},           // dimmer
    {0x3D, {BTHome::ObjectType::Unsigned, 2}},           // count
    {0x3E, {BTHome::ObjectType::Unsigned, 4}},           // count
    {0x3F, {BTHome::ObjectType::Signed,   2, 10}},       // rotation
    {0x40, {BTHome::ObjectType::Unsigned, 2}},           // distance (mm)
    {0x41, {BTHome::ObjectType::Unsigned, 2, 10}},       // distance (m)
    {0x42, {BTHome::ObjectType::Unsigned, 3, 1000}},     // duration
    {0x43, {BTHome::ObjectType::Unsigned, 2, 1000}},     // current
    {0x44, {BTHome::ObjectType::Unsigned, 2, 100}},      // speed
    {0x45, {BTHome::ObjectType::Signed,   2, 10}},       // temperature
    {0x46, {BTHome::ObjectType::Unsigned, 1, 10}},       // uv index
    {0x47, {BTHome::ObjectType::Unsigned, 2, 10}},       // volume
    {0x48, {BTHome::ObjectType::Unsigned, 2, 1000}},     // volume
    {0x49, {BTHome::ObjectType::Unsigned, 2, 1000}},     // volume flow rate
    {0x4A, {BTHome::ObjectType::Unsigned, 2, 10}},       // voltage
    {0x4B, {BTHome::ObjectType::Unsigned, 3, 1000}},     // gas
    {0x4C, {BTHome::ObjectType::Unsigned, 4, 1000}},     // gas
    {0x4D, {BTHome::ObjectType::Unsigned, 4, 1000}},     // energy
    {0x4E, {BTHome::ObjectType::Unsigned, 4, 1000}},     // volume
    {0x4F, {BTHome::ObjectType::Unsigned, 4, 1000}},     // water
    {0x50, {BTHome::ObjectType::Unsigned, 4}},           // timestamp
    {0x51, {BTHome::ObjectType::Unsigned, 2, 1000}},     // acceleration
    {0x52, {BTHome::ObjectType::Unsigned, 2, 1000}},     // gyroscope
    {0x55, {BTHome::ObjectType::Unsigned, 4, 1000}},     // volume storage
    {0x56, {BTHome::ObjectType::Unsigned, 2}},           // conductivity
    {0x57, {BTHome::ObjectType::Signed,   1}},           // temperature
    {0x58, {BTHome::ObjectType::Signed,   1, 1 / 0.35}}, // temperature
    {0x59, {BTHome::ObjectType::Signed,   1}},           // count
    {0x5A, {BTHome::ObjectType::Signed,   2}},           // count
    {0x5B, {BTHome::ObjectType::Signed,   4}},           // count
    {0x5C, {BTHome::ObjectType::Signed,   4, 100}},      // power
    {0x5D, {BTHome::ObjectType::Signed,   2, 1000}},     // current
    {0x5E, {BTHome::ObjectType::Unsigned, 2, 100}},      // direction
    {0x5F, {BTHome::ObjectType::Unsigned, 2, 10}},       // precipitation
    {0x60, {BTHome::ObjectType::Unsigned, 1}},           // channel
    {0x61, {BTHome::ObjectType::Unsigned, 2}},           // rotational speed
    {0x62, {BTHome::ObjectType::Signed,   4, 1000000}},  // speed
    {0x63, {BTHome::ObjectType::Signed,   4, 1000000}},  // acceleration
    {0x64, {BTHome::ObjectType::Unsigned, 1}},           // light level
    {0x65, {BTHome::ObjectType::Unsigned, 1}},           // settings revision
    {0x66, {BTHome::ObjectType::Unsigned, 2, 100}},      // frequency
    {0x67, {BTHome::ObjectType::Unsigned, 1}},           // progress
    {0xF0, {BTHome::ObjectType::Unsigned, 2}},           // device type id
    {0xF1, {BTHome::ObjectType::Unsigned, 4}},           // firmware version
    {0xF2, {BTHome::ObjectType::Unsigned, 3}}            // firmware version
};

static const QMap <quint8, QString> exposeList =
{
    {0x01, "battery"},
    {0x02, "temperature"},
    {0x03, "humidity"},
    {0x04, "pressure"},
    {0x05, "illuminance"},
    {0x0C, "voltage"},
    {0x11, "contact"},
    {0x12, "co2"},
    {0x1A, "contact"},
    {0x1B, "contact"},
    {0x20, "waterLeak"},
    {0x21, "motion"},
    {0x2D, "contact"},
    {0x2E, "humidity"},
    {0x3A, "action"},
    {0x3C, "action"},
    {0x45, "temperature"},
    {0x4A, "voltage"},
    {0x57, "temperature"},
    {0x58, "temperature"}
};

static const QMap <quint8, QString> buttonList =
{
    {0x01, "singleClick"},
    {0x02, "doubleClick"},
    {0x03, "tripleClick"},
    {0x04, "hold"},
    {0x80, "hold"},
    {0x81, "release"}
};

static const QMap <quint8, QString> dimmerList =
{
    {0x01, "rotateLeft"},
    {0x02, "rotateRight"}
};

bool BTHome::parseData(const QString &uuid, const QByteArray &data)
{
    const Endpoint &endpoint = m_endpoints.value(DEFAULT_ENDPOINT);
    QList <QString> list, names, exposes;
    QList <QVariant> values;
    qint16 packetId = -1;
    bool event = false, update = false, check = false;
    int offset = 1;

    if (uuid != SERVICE_UUID_BTHOME || data.isEmpty() || (data.at(0) & 0xE1) != 0x40)
        return false;

    while (offset < data.length())
    {
        quint8 id = static_cast <quint8> (data.at(offset++));
        objectStruct object = objectList.value(id);
        qint64 value = 0;

        if (!objectList.contains(id) || offset + object.size > data.length())
            break;

        for (int i = object.size - 1; i >= 0; i--)
            value = value << 8 | static_cast <quint8> (data.at(offset + i));

        offset += object.size;

        if (!id)
        {
            packetId = static_cast <qint16> (value);
            continue;
        }

        if (!exposeList.contains(id))
            continue;

        if (object.type == ObjectType::Signed && value & (1LL << (object.size * 8 - 1)))
            value -= 1LL << (object.size * 8);

        switch (object.type)
        {
            case ObjectType::Binary:
                values.append(value ? true : false);
                break;

            case ObjectType::Button:
                values.append(buttonList.contains(static_cast <quint8> (value)) ? QVariant(buttonList.value(static_cast <quint8> (value))) : QVariant());
                event = true;
                break;

            case ObjectType::Dimmer:
                values.append(dimmerList.contains(static_cast <quint8> (value)) ? QVariant(dimmerList.value(static_cast <quint8> (value))) : QVariant());
                event = true;
                break;

            default:
                values.append(object.divider != 1 ? QVariant(value / object.divider) : QVariant(value));
                break;
        }

        list.append(exposeList.value(id));
    }

    if (event && packetId >= 0)
    {
        if (m_packetId == packetId)
            return false;

        m_packetId = packetId;
    }

    if (m_passive != static_cast <bool> (data.at(0) & 0x04))
    {
        m_passive = data.at(0) & 0x04;
        update = true;
    }

    for (int i = 0; i < list.count(); i++)
        names.append(list.count(list.at(i)) > 1 ? QString("%1_%2").arg(list.at(i)).arg(list.mid(0, i).count(list.at(i)) + 1) : list.at(i));

    for (int i = 0; i < endpoint->exposes().count(); i++)
        exposes.append(endpoint->exposes().at(i)->name());

    for (int i = 0; i < names.count(); i++)
    {
        if (exposes.contains(names.at(i)))
            continue;

        addExpose(names.at(i));
        update = true;
    }

    if (update)
        emit deviceUpdated(this);

    for (int i = 0; i < names.count(); i++)
    {
        if (!values.at(i).isValid() || endpoint->properties().value(names.at(i)) == values.at(i))
            continue;

        endpoint->properties().insert(names.at(i), values.at(i));
        check = true;
    }

    if (check)
        emit endpointUpdated(this);

    return check;
}
