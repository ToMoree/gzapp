#include "jsonparser.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QMetaObject>
#include <QtConcurrent/QtConcurrent>

JsonParser::JsonParser()
{

}
QString JsonParser::variant2JsonStr(const QVariant &iVariant)
{
    QVariant::Type type = iVariant.type();
    if(type == QVariant::Map){
        return QString(QJsonDocument(QJsonObject().fromVariantMap(iVariant.toMap())).toJson(QJsonDocument::Indented));

    }else if(type == QVariant::Hash){
        return QString(QJsonDocument(QJsonObject().fromVariantHash(iVariant.toHash())).toJson(QJsonDocument::Indented));

    }else if(type == QVariant::List || type == QVariant::StringList){
        return QString(QJsonDocument(QJsonArray().fromVariantList(iVariant.toList())).toJson(QJsonDocument::Indented));

    } else if ( type == QVariant::Bool ){
        return (iVariant.toBool() ? "true" : "false" );

    }else if (type == QVariant::ULongLong ) { // large unsigned number?
        return QByteArray::number(iVariant.value<qulonglong>() );

    } else if (type == QVariant::UInt ) { // unsigned int number?
        return QByteArray::number(iVariant.value<quint32>() );

    } else if (iVariant.canConvert<qlonglong>() ) { // any signed number?
        return QByteArray::number(iVariant.value<qlonglong>() );

    } else if (iVariant.canConvert<int>() ) { // unsigned short number?
        return QByteArray::number(iVariant.value<int>() );

    } else if (iVariant.canConvert<QString>() ){ // can value be converted to string?
        // this will catch QDate, QDateTime, QUrl, ...
        return iVariant.toString();
    }else{
        return QString().arg(QLatin1String(iVariant.typeName()),
                             QLatin1String(" is not supported by JsonParser.\n"));
    }
}

QFuture<QString> JsonParser::asyncVariant2JsonStr(const QVariant &iVariant)
{
    return QtConcurrent::run([iVariant]() {
        return variant2JsonStr(iVariant);
    });
}

QString JsonParser::object2JsonStr(const QObject *iObj)
{
    return variant2JsonStr(object2Variant(iObj));
}

QVariant JsonParser::object2Variant(const QObject *object, const QStringList &ignoredProperties)
{
    QVariantMap result;
    const QMetaObject *metaobject = object->metaObject();
    int count = metaobject->propertyCount();
    for (int i = 0; i < count; ++i) {
        QMetaProperty metaproperty = metaobject->property(i);
        const char *name = metaproperty.name();

        if (!metaproperty.isReadable() || ignoredProperties.contains(QLatin1String(name)))
            continue;

        QVariant value = object->property(name);
        result[QLatin1String(name)] = value;
    }
    return result;
}

void JsonParser::variant2object(const QVariantMap &variant, QObject *object)
{
    const QMetaObject *metaobject = object->metaObject();

    for (QVariantMap::const_iterator iter = variant.constBegin(),
         end = variant.constEnd(); iter != end; ++iter) {
        int pIdx = metaobject->indexOfProperty(iter.key().toLatin1() );

        // Skip this property if it's not found in the meta-object
        if ( pIdx < 0 ) {
            continue;
        }

        QMetaProperty metaproperty = metaobject->property(pIdx);
        QVariant::Type type = metaproperty.type();
        QVariant v( iter.value());
        if (v.canConvert( type )) {
            v.convert( type );
            metaproperty.write( object, v );

        } else if (QLatin1String("QVariant") == QLatin1String(metaproperty.typeName())) {
            metaproperty.write( object, v );
        }
    }
}
