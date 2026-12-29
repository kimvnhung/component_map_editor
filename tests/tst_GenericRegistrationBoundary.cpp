#include <QtTest>
#include "extensions/contracts/ExtensionContractRegistry.h"
#include "extensions/contracts/IComponentTypeProvider.h"

class tst_GenericRegistrationBoundary : public QObject {
    Q_OBJECT
private slots:
    void registryAcceptsApplicationProvider();
    void duplicateProviderIsRejected();
};

namespace {
class Provider final : public IComponentTypeProvider {
public:
    QString providerId() const override { return QStringLiteral("test.provider"); }
    QStringList componentTypeIds() const override { return {}; }
    QVariantMap componentTypeDescriptor(const QString &) const override { return {}; }
    QVariantMap defaultComponentProperties(const QString &) const override { return {}; }
};
}

void tst_GenericRegistrationBoundary::registryAcceptsApplicationProvider()
{
    ExtensionContractRegistry registry(ExtensionApiVersion{1, 0, 0});
    QString error;
    Provider provider;
    QVERIFY2(registry.registerComponentTypeProvider(&provider, &error), qPrintable(error));
    QCOMPARE(registry.componentTypeProviders().size(), 1);
}

void tst_GenericRegistrationBoundary::duplicateProviderIsRejected()
{
    ExtensionContractRegistry registry(ExtensionApiVersion{1, 0, 0});
    QString error;
    Provider first;
    Provider second;
    QVERIFY(registry.registerComponentTypeProvider(&first, &error));
    QVERIFY(!registry.registerComponentTypeProvider(&second, &error));
    QVERIFY(!error.isEmpty());
}

QTEST_MAIN(tst_GenericRegistrationBoundary)
#include "tst_GenericRegistrationBoundary.moc"
