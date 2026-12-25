#ifndef CUSTOMIZE_PIPELINEPROPERTYSCHEMAPROVIDER_H
#define CUSTOMIZE_PIPELINEPROPERTYSCHEMAPROVIDER_H

#include <extensions/contracts/IPropertySchemaProvider.h>

class PipelinePropertySchemaProvider : public IPropertySchemaProvider
{
public:
    QString providerId() const override;
    QStringList schemaTargets() const override;
    QVariantList propertySchema(const QString &targetId) const override;
};

#endif // CUSTOMIZE_PIPELINEPROPERTYSCHEMAPROVIDER_H
