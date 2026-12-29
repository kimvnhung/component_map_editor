#ifndef ORDERPROPERTYSCHEMAPROVIDER_H
#define ORDERPROPERTYSCHEMAPROVIDER_H

#include "extensions/contracts/IPropertySchemaProvider.h"

class OrderPropertySchemaProvider : public IPropertySchemaProvider
{
public:
    QString providerId() const override;
    QStringList schemaTargets() const override;
    QVariantList propertySchema(const QString &targetId) const override;
};

#endif // ORDERPROPERTYSCHEMAPROVIDER_H
