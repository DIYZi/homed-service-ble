#ifndef ADAPTER_H
#define ADAPTER_H

#include <QDBusArgument>
#include <QDBusConnection>
#include <QSettings>

typedef QMap <QString, QVariant> PropertyList;
typedef QMap <QString, PropertyList> InterfaceList;

class Adapter : public QObject
{
    Q_OBJECT

public:

    Adapter(QSettings *config, QObject *parent);

private:

    QDBusConnection m_bus;
    QString m_path;
    bool m_debug;

    void startDiscovery(void);
    void parseProperties(const QString &path, const PropertyList &properties);

private slots:

    void interfacesAdded(const QDBusMessage &message);
    void propertiesChanged(const QDBusMessage &message);

signals:

    void dataReceived(const QString &address, const QString &uuid, const QByteArray &data, qint16 rssi);

};

#endif
