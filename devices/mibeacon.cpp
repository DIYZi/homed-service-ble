#include <QtEndian>
#include <cmath>
#include <cstring>
#include "mibeacon.h"
#include "expose.h"

namespace {

const quint8 sbox[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

inline quint8 xtime(quint8 x)
{
    return static_cast <quint8> ((x << 1) ^ ((x & 0x80) ? 0x1b : 0x00));
}

void aesKeyExpansion(const quint8 *key, quint8 *rk)
{
    memcpy(rk, key, 16);

    quint8 rcon = 1;

    for (int i = 16; i < 176; i += 4)
    {
        quint8 t[4] = {rk[i - 4], rk[i - 3], rk[i - 2], rk[i - 1]};

        if ((i % 16) == 0)
        {
            quint8 tmp = t[0];

            t[0] = sbox[t[1]] ^ rcon;
            t[1] = sbox[t[2]];
            t[2] = sbox[t[3]];
            t[3] = sbox[tmp];
            rcon = xtime(rcon);
        }

        for (int j = 0; j < 4; j++)
            rk[i + j] = rk[i - 16 + j] ^ t[j];
    }
}

void aesEncryptBlock(const quint8 *rk, const quint8 *in, quint8 *out)
{
    quint8 s[16];

    for (int i = 0; i < 16; i++)
        s[i] = in[i] ^ rk[i];

    for (int round = 1; round <= 10; round++)
    {
        for (int i = 0; i < 16; i++)
            s[i] = sbox[s[i]];

        quint8 t;

        t = s[1]; s[1] = s[5]; s[5] = s[9]; s[9] = s[13]; s[13] = t;
        t = s[2]; s[2] = s[10]; s[10] = t; t = s[6]; s[6] = s[14]; s[14] = t;
        t = s[3]; s[3] = s[15]; s[15] = s[11]; s[11] = s[7]; s[7] = t;

        if (round < 10)
        {
            for (int c = 0; c < 4; c++)
            {
                quint8 *col = s + 4 * c;
                quint8 a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
                quint8 t0 = a0 ^ a1 ^ a2 ^ a3;

                col[0] ^= t0 ^ xtime(a0 ^ a1);
                col[1] ^= t0 ^ xtime(a1 ^ a2);
                col[2] ^= t0 ^ xtime(a2 ^ a3);
                col[3] ^= t0 ^ xtime(a3 ^ a0);
            }
        }

        for (int i = 0; i < 16; i++)
            s[i] ^= rk[16 * round + i];
    }

    memcpy(out, s, 16);
}

bool ccmDecrypt(const QByteArray &key, const QByteArray &nonce, const QByteArray &aad, const QByteArray &cipher, const QByteArray &tag, QByteArray &plain)
{
    if (key.size() != 16 || nonce.size() != 12 || tag.size() != 4)
        return false;

    const int L = 3, t = 4;
    quint8 rk[176], block[16], stream[16], mac[16], b[16];

    aesKeyExpansion(reinterpret_cast <const quint8*> (key.constData()), rk);

    int size = cipher.size();
    plain.resize(size);

    memset(block, 0, sizeof(block));
    block[0] = static_cast <quint8> (L - 1);
    memcpy(block + 1, nonce.constData(), 12);

    int blocks = (size + 15) / 16;

    for (int i = 1; i <= blocks; i++)
    {
        block[13] = (i >> 16) & 0xff;
        block[14] = (i >> 8) & 0xff;
        block[15] = i & 0xff;
        aesEncryptBlock(rk, block, stream);

        for (int j = 0; j < 16; j++)
        {
            int p = (i - 1) * 16 + j;

            if (p >= size)
                break;

            plain[p] = cipher[p] ^ stream[j];
        }
    }

    block[13] = 0; block[14] = 0; block[15] = 0;
    aesEncryptBlock(rk, block, stream);

    memset(b, 0, sizeof(b));
    b[0] = static_cast <quint8> (0x40 | (((t - 2) / 2) << 3) | (L - 1));
    memcpy(b + 1, nonce.constData(), 12);
    b[13] = (size >> 16) & 0xff;
    b[14] = (size >> 8) & 0xff;
    b[15] = size & 0xff;
    aesEncryptBlock(rk, b, mac);

    if (!aad.isEmpty())
    {
        QByteArray ab;
        int alen = aad.size();

        ab.append(static_cast <char> ((alen >> 8) & 0xff));
        ab.append(static_cast <char> (alen & 0xff));
        ab.append(aad);

        while (ab.size() % 16)
            ab.append('\0');

        for (int off = 0; off < ab.size(); off += 16)
        {
            for (int i = 0; i < 16; i++)
                mac[i] ^= static_cast <quint8> (ab.at(off + i));

            aesEncryptBlock(rk, mac, mac);
        }
    }

    QByteArray pb = plain;

    while (pb.size() % 16)
        pb.append('\0');

    for (int off = 0; off < pb.size(); off += 16)
    {
        for (int i = 0; i < 16; i++)
            mac[i] ^= static_cast <quint8> (pb.at(off + i));

        aesEncryptBlock(rk, mac, mac);
    }

    quint8 diff = 0;

    for (int i = 0; i < t; i++)
        diff |= (mac[i] ^ stream[i]) ^ static_cast <quint8> (tag.at(i));

    return !diff;
}

QString modelFromProductId(quint16 productId)
{
    switch (productId)
    {
        case 0x045B: return "LYWSD02";
        case 0x01AA: return "MJ_HT_V1";
        case 0x0391: return "MMC-W505";
        case 0x9AB9: return "MJWSD07MMC";
        default: return QString();
    }
}

}

MiBeacon::MiBeacon(const QString &address, const QString &name, QMap <QString, QVariant> &exposeOptions, const QByteArray &key) :
    DeviceObject(address, name, exposeOptions), m_key(key)
{
    QStringList parts = address.split(':');

    m_type = "mibeacon";

    for (int i = parts.count() - 1; i >= 0; i--)
        m_mac.append(static_cast <char> (parts.at(i).toUInt(nullptr, 16)));
}

bool MiBeacon::parseData(const QString &uuid, const QByteArray &data)
{
    const Endpoint &endpoint = m_endpoints.value(DEFAULT_ENDPOINT);
    QList <QString> names;
    QList <QVariant> values;
    QByteArray payload;
    quint16 frctrl;
    int version, offset = 5;
    bool mesh, objectInclude, capabilityInclude, macInclude, encrypted;

    if (uuid != SERVICE_UUID_MIBEACON || data.length() < 5)
        return false;

    quint16 productId = static_cast <quint8> (data.at(2)) | static_cast <quint16> (static_cast <quint8> (data.at(3))) << 8;
    QString model = modelFromProductId(productId);

    if (!model.isEmpty() && (m_type != model || description() != model))
    {
        m_type = model;
        setDescription(model);
        emit deviceUpdated(this);
    }

    frctrl = static_cast <quint8> (data.at(0)) | static_cast <quint16> (static_cast <quint8> (data.at(1))) << 8;
    version = frctrl >> 12;
    mesh = (frctrl >> 7) & 0x01;
    objectInclude = (frctrl >> 6) & 0x01;
    capabilityInclude = (frctrl >> 5) & 0x01;
    macInclude = (frctrl >> 4) & 0x01;
    encrypted = (frctrl >> 3) & 0x01;

    if (mesh || version < 2 || !objectInclude)
        return false;

    if (macInclude)
    {
        if (data.length() < offset + 6 || data.mid(offset, 6) != m_mac)
            return false;

        offset += 6;
    }

    if (capabilityInclude)
    {
        quint8 capability;

        if (data.length() <= offset)
            return false;

        capability = static_cast <quint8> (data.at(offset++));

        if (capability & 0x20)
        {
            if (data.length() <= offset)
                return false;

            offset++;
        }
    }

    if (data.length() <= offset)
        return false;

    if (encrypted)
    {
        int size = data.length() - offset - 7;

        if (version < 4 || m_key.length() != 16 || size < 1)
            return false;

        QByteArray nonce = m_mac + data.mid(2, 3) + data.mid(data.length() - 7, 3);

        if (!ccmDecrypt(m_key, nonce, QByteArray(1, 0x11), data.mid(offset, size), data.mid(data.length() - 4, 4), payload))
            return false;
    }
    else
    {
        payload = data.mid(offset);
    }

    int pos = 0;

    while (pos + 3 <= payload.length())
    {
        quint16 type = static_cast <quint8> (payload.at(pos)) | static_cast <quint16> (static_cast <quint8> (payload.at(pos + 1))) << 8;
        quint8 length = static_cast <quint8> (payload.at(pos + 2));
        QByteArray value;

        if (length < 1 || length > 4 || pos + 3 + length > payload.length())
            break;

        value = payload.mid(pos + 3, length);
        pos += 3 + length;

        switch (type)
        {
            case 0x0003: // motion
                if (length == 1)
                {
                    names.append("motion");
                    values.append(static_cast <bool> (value.at(0)));
                }
                break;

            case 0x000A: // body temperature, int16 LE, 0.01 C
                if (length == 2)
                {
                    qint16 raw = qFromLittleEndian <qint16> (reinterpret_cast <const uchar*> (value.constData()));

                    if (raw != 0)
                    {
                        bool accept = true;

                        if (productId == 0x0391 && payload.length() - pos == 1)
                        {
                            // MMC-W505 / miaomiaoce.thermo.t10: trailing status byte after the object:
                            // 0x02 - idle / display "L" (below 32 C), 0x07 - quick result (30 s),
                            // 0x05 - precise measurement in progress (repeats quick result),
                            // 0x08 - precise result (after 5 min total).
                            quint8 status = static_cast <quint8> (payload.at(pos));

                            if (status == 0x05)
                                accept = !endpoint->properties().contains("temperature");
                            else if (status != 0x07 && status != 0x08)
                                accept = false;
                        }

                        if (accept)
                        {
                            names.append("temperature");
                            values.append(raw / 100.0);
                        }
                    }
                }
                break;

            case 0x1004: // temperature, int16 LE, 0.1 C
                if (length == 2)
                {
                    names.append("temperature");
                    values.append(qFromLittleEndian <qint16> (reinterpret_cast <const uchar*> (value.constData())) / 10.0);
                }
                break;

            case 0x1006: // humidity, uint16 LE, 0.1 %
                if (length == 2)
                {
                    names.append("humidity");
                    values.append(qFromLittleEndian <quint16> (reinterpret_cast <const uchar*> (value.constData())) / 10.0);
                }
                break;

            case 0x1007: // illuminance, uint24 LE
                if (length == 3)
                {
                    quint32 v = static_cast <quint8> (value.at(0)) | static_cast <quint32> (static_cast <quint8> (value.at(1))) << 8 | static_cast <quint32> (static_cast <quint8> (value.at(2))) << 16;

                    names.append("illuminance");
                    values.append(v);
                }
                break;

            case 0x1008: // moisture, uint8
                if (length == 1)
                {
                    names.append("moisture");
                    values.append(static_cast <quint8> (value.at(0)));
                }
                break;

            case 0x100A: // battery, uint8
            case 0x4803:
            case 0x5003:
                if (length == 1)
                {
                    names.append("battery");
                    values.append(static_cast <quint8> (value.at(0)));
                }
                break;

            case 0x100D: // temperature + humidity, int16 LE each, 0.1
                if (length == 4)
                {
                    names.append("temperature");
                    values.append(qFromLittleEndian <qint16> (reinterpret_cast <const uchar*> (value.constData())) / 10.0);
                    names.append("humidity");
                    values.append(qFromLittleEndian <qint16> (reinterpret_cast <const uchar*> (value.constData()) + 2) / 10.0);
                }
                break;

            case 0x4C01: // MiaoMiaoce temperature, float32 LE
            case 0x5C01: // temperature, float32 LE
                if (length == 4)
                {
                    float f;

                    memcpy(&f, value.constData(), sizeof(f));
                    names.append("temperature");
                    values.append(std::round(f * 10.0) / 10.0);
                }
                break;

            case 0x4C02: // MiaoMiaoce humidity, uint8
            case 0x5C02: // humidity, uint8
                if (length == 1)
                {
                    names.append("humidity");
                    values.append(static_cast <quint8> (value.at(0)));
                }
                break;

            case 0x4C08: // humidity, float32 LE
                if (length == 4)
                {
                    float f;

                    memcpy(&f, value.constData(), sizeof(f));
                    names.append("humidity");
                    values.append(std::round(f * 10.0) / 10.0);
                }
                break;

            case 0x601D: // CO2, uint16 LE, ppm
                if (length == 2)
                {
                    names.append("co2");
                    values.append(qFromLittleEndian <quint16> (reinterpret_cast <const uchar*> (value.constData())));
                }
                break;

            default:
                break;
        }
    }

    if (names.isEmpty())
        return false;

    bool update = false, check = false;

    for (int i = 0; i < names.count(); i++)
        if (addExpose(names.at(i)))
            update = true;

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
