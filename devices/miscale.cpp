#include <cmath>
#include "miscale.h"

bool MiScale::parseData(const QString &uuid, const QByteArray &data)
{
    const Endpoint &endpoint = m_endpoints.value(DEFAULT_ENDPOINT);
    bool body = uuid == SERVICE_UUID_MISCALE_BODY;
    QString model = body ? "XMTZC05HM" : "XMTZC04HM";
    bool typeChanged = false;

    if (uuid != SERVICE_UUID_MISCALE && !body)
        return false;

    if (m_type != model || description() != model)
    {
        m_type = model;
        setDescription(model);
        typeChanged = true;
        emit deviceUpdated(this);
    }

    if (!body)
    {
        double weight;

        if (data.length() != 10 || !(data.at(0) & 0x20))
            return typeChanged;

        if (addExpose("weight"))
            emit deviceUpdated(this);

        weight = static_cast <quint8> (data.at(1)) | static_cast <quint8> (data.at(2)) << 8;

        if (data.at(0) & 0x01)
            weight = weight / 100 * 0.45359237;
        else if (data.at(0) & 0x10)
            weight = weight / 100 / 2;
        else
            weight = weight / 200;

        if (endpoint->properties().value("weight") == weight)
            return typeChanged;

        endpoint->properties().insert("weight", weight);
        emit endpointUpdated(this);
        return true;
    }

    // Mi Body Composition Scale 2 (XMTZC05HM, "MIBFS"), service 0x181b, 13 bytes:
    // [0] units: 0x03 lb, otherwise kg, [1] flags: 0x02 impedance present,
    // 0x20 stabilized, 0x80 removed, [9..10] impedance (uint16 LE),
    // [11..12] weight (uint16 LE, kg = /200, lb = /100).
    if (data.length() != 13)
        return typeChanged;

    quint8 unit = static_cast <quint8> (data.at(0));
    quint8 ctrl = static_cast <quint8> (data.at(1));

    if (!(ctrl & 0x20) || (ctrl & 0x80))
        return typeChanged;

    quint16 raw = static_cast <quint8> (data.at(11)) | static_cast <quint16> (static_cast <quint8> (data.at(12))) << 8;

    if (!raw)
        return typeChanged;

    double weight = unit == 0x03 ? raw / 100.0 * 0.45359237 : raw / 200.0;
    weight = std::round(weight * 100.0) / 100.0;

    quint16 rawImpedance = static_cast <quint8> (data.at(9)) | static_cast <quint16> (static_cast <quint8> (data.at(10))) << 8;
    int impedance = 0;

    if ((ctrl & 0x02) && rawImpedance && rawImpedance != 0xffff)
        impedance = rawImpedance;

    bool weightAdded = addExpose("weight");
    bool impedanceAdded = addExpose("impedance");
    bool update = weightAdded || impedanceAdded;

    if (update)
        emit deviceUpdated(this);

    bool check = false;

    if (endpoint->properties().value("weight") != weight)
    {
        endpoint->properties().insert("weight", weight);
        check = true;
    }

    if (endpoint->properties().value("impedance") != impedance)
    {
        endpoint->properties().insert("impedance", impedance);
        check = true;
    }

    if (check)
        emit endpointUpdated(this);

    return check || update || typeChanged;
}
