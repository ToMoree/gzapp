#ifndef JSONPARSER_H
#define JSONPARSER_H

#include <QString>
#include <QVariant>
#include <QFuture>

class JsonParser
{
public:
    JsonParser();
    //variant -> json string
    static QString variant2JsonStr(const QVariant& iVariant);
    //you may user QFutureWatcher to asynchronously get json str
    /*
     * QFutureWatcher<QString> watcher;
     * QObject::connect(&watcher, &QFutureWatcher<QString>::finished, [&watcher]() {
     *      QString result = watcher.future().result();
     *      qDebug() << "Asynchronous JSON String:" << result;
    });
    */
    static QFuture<QString> asyncVariant2JsonStr(const QVariant& iVariant);
    //obj -> json string
    static QString object2JsonStr(const QObject *iObj);

    //obj -> variant
    static QVariant object2Variant(const QObject* object, const QStringList& ignoredProperties = QStringList(QString(QLatin1String("objectName"))));
    //variant -> obj
    static void variant2object(const QVariantMap& variant, QObject* object);
private:

};

#endif // JSONPARSER_H
