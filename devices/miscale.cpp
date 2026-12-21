// TODO: !!! THIS PARSER IS WRITTEN VERY POORLY, IT WAS NEVER REVIEWED AND MUST BE REWRITTEN !!!

#include "miscale.h"

bool MiScale::parseData(const QString &uuid, const QByteArray &data)
{
    const Endpoint &endpoint = m_endpoints.value(DEFAULT_ENDPOINT);
    double weight;

    if (uuid != SERVICE_UUID_MISCALE || data.length() != 10 || !(data.at(0) & 0x20))
        return false;

    if (endpoint->exposes().isEmpty())
    {
        addExpose("weight");
        emit deviceUpdated(this);
    }

    weight = static_cast <quint8> (data.at(1)) | static_cast <quint8> (data.at(2)) << 8;

    if (data.at(0) & 0x01)
        weight = weight / 100 * 0.45359237;
    else if (data.at(0) & 0x10)
        weight = weight / 100 / 2;
    else
        weight = weight / 200;

    if (endpoint->properties().value("weight") == weight)
        return false;

    endpoint->properties().insert("weight", weight);
    emit endpointUpdated(this);
    return true;
}
