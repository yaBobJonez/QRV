#include <QtTest>
#include <QSignalSpy>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include "channelDialog.h"
#include "nvrDialog.h"

class DialogsTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    void testCreateNvrDialog();
    void testEditNvrDialog();
    void testCreateChannelDialog();
    void testEditChannelDialog();

private:
    static bool copyFixtureToAppData(const QString &deviceKind, const QString &driverName);
    static void acceptAndWait(QDialog &dialog);
    template <typename T>
    static T *requireChild(QObject *parent, const char *name);

    NVR *makeNvr(const QString &name, const QString &driverName = "TestDriver") const;

    QNetworkAccessManager *nm = nullptr;
};


void DialogsTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(copyFixtureToAppData("NVR", "TestDriver"));
    nm = new QNetworkAccessManager();
}

void DialogsTest::cleanupTestCase()
{
    delete nm;
}


template <typename T>
T *DialogsTest::requireChild(QObject *parent, const char *name)
{
    auto *child = parent->findChild<T*>(name);
    if (!child)
        qFatal("Missing child widget: %s", name);
    return child;
}

bool DialogsTest::copyFixtureToAppData(const QString &deviceKind, const QString &driverName)
{
    const QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString source = QFileInfo(__FILE__).absoluteDir().filePath(driverName + ".toml");
    const QString destination = QDir(basePath).filePath(QString("drivers/%1/%2.toml").arg(deviceKind, driverName));

    QDir().mkpath(QFileInfo(destination).absolutePath());
    QFile::remove(destination);
    return QFile::copy(source, destination);
}

void DialogsTest::acceptAndWait(QDialog &dialog)
{
    QSignalSpy acceptedSpy(&dialog, &QDialog::accepted);
    QVERIFY(acceptedSpy.isValid());
    QMetaObject::invokeMethod(&dialog, "on_buttonBox_accepted", Qt::DirectConnection);
    QVERIFY(acceptedSpy.wait(5000));
}

NVR *DialogsTest::makeNvr(const QString &name, const QString &driverName) const
{
    auto *nvr = new NVR(name, "127.0.0.1", 554, "admin", "secret");
    nvr->setDriver(nm, driverName);
    return nvr;
}


void DialogsTest::testCreateNvrDialog()
{
    NvrDialog dialog(nm, QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/drivers");

    requireChild<QLineEdit>(&dialog, "nameEdit")->setText("Front Gate NVR");
    requireChild<QLineEdit>(&dialog, "ipEdit")->setText("127.0.0.1");
    requireChild<QSpinBox>(&dialog, "portSpin")->setValue(554);
    requireChild<QLineEdit>(&dialog, "usernameEdit")->setText("admin");
    requireChild<QLineEdit>(&dialog, "passwordEdit")->setText("secret");
    requireChild<QComboBox>(&dialog, "driverCombo")->setCurrentText("TestDriver");

    acceptAndWait(dialog);

    QVERIFY(dialog.device);
    auto *nvr = static_cast<NVR*>(dialog.device);
    QCOMPARE(nvr->name, "Front Gate NVR");
    QCOMPARE(nvr->ip, "127.0.0.1");
    QCOMPARE(nvr->port, 554);
    QCOMPARE(nvr->username, "admin");
    QCOMPARE(nvr->password, "secret");
    QCOMPARE(nvr->driver->name, "TestDriver");
    QCOMPARE(nvr->status, "Online");
    QCOMPARE(nvr->channels.size(), 3u);
    QCOMPARE(nvr->channels[0]->name, "Channel 1");
    QCOMPARE(nvr->channels[0]->stream, 1);
    QCOMPARE(nvr->channels[0]->substreams, (QList<int>{1}));
    QCOMPARE(nvr->channels[0]->status, "Online");
    QCOMPARE(nvr->channels[1]->name, "Living Room");
    QCOMPARE(nvr->channels[1]->stream, 7);
    QCOMPARE(nvr->channels[1]->substreams, (QList<int>{2, 3}));
    QCOMPARE(nvr->channels[1]->status, "Online");
    QCOMPARE(nvr->channels[2]->name, "Garage");
    QCOMPARE(nvr->channels[2]->stream, 9);
    QCOMPARE(nvr->channels[2]->substreams, (QList<int>{1, 3}));
    QCOMPARE(nvr->channels[2]->status, "Offline");

    delete dialog.device;
    dialog.device = nullptr;
}

void DialogsTest::testEditNvrDialog()
{
    auto *nvr = makeNvr("Warehouse NVR");
    nvr->addChannel(new Channel(nvr, QUuid::createUuid(), "Hallway", 1, {1}));
    nvr->addChannel(new Channel(nvr, QUuid::createUuid(), "Room 404", 2, {1}));

    NvrDialog dialog(nm, QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/drivers", nvr);

    QCOMPARE(requireChild<QLineEdit>(&dialog, "nameEdit")->text(), "Warehouse NVR");
    QCOMPARE(requireChild<QLineEdit>(&dialog, "ipEdit")->text(), "127.0.0.1");
    QCOMPARE(requireChild<QComboBox>(&dialog, "driverCombo")->currentText(), "TestDriver");

    requireChild<QLineEdit>(&dialog, "nameEdit")->setText("Warehouse NVR Updated");
    requireChild<QLineEdit>(&dialog, "ipEdit")->setText("127.0.0.42");
    requireChild<QSpinBox>(&dialog, "portSpin")->setValue(8554);
    requireChild<QLineEdit>(&dialog, "usernameEdit")->setText("operator");
    requireChild<QLineEdit>(&dialog, "passwordEdit")->setText("newsecret");

    acceptAndWait(dialog);

    QCOMPARE(nvr->name, "Warehouse NVR Updated");
    QCOMPARE(nvr->ip, "127.0.0.42");
    QCOMPARE(nvr->port, 8554);
    QCOMPARE(nvr->username, "operator");
    QCOMPARE(nvr->password, "newsecret");
    QCOMPARE(nvr->status, "Online");
    QCOMPARE(nvr->channels.size(), 2u);
    QCOMPARE(nvr->channels[0]->status, "Online");
    QCOMPARE(nvr->channels[1]->status, "Offline");

    delete nvr;
}

void DialogsTest::testCreateChannelDialog()
{
    auto *nvr = makeNvr("Channel NVR");
    ChannelDialog dialog(nm, nvr);

    requireChild<QLineEdit>(&dialog, "nameEdit")->setText("Loading Dock");
    requireChild<QSpinBox>(&dialog, "streamsSpin")->setValue(1);
    requireChild<QLineEdit>(&dialog, "substreamsEdit")->setText("1, 2");

    acceptAndWait(dialog);

    QVERIFY(dialog.channel);
    QCOMPARE(dialog.channel->name, "Loading Dock");
    QCOMPARE(dialog.channel->stream, 1);
    QCOMPARE(dialog.channel->substreams, (QList<int>{1, 2}));
    QCOMPARE(dialog.channel->status, "Online");

    delete dialog.channel;
    dialog.channel = nullptr;
    delete nvr;
}

void DialogsTest::testEditChannelDialog()
{
    auto *nvr = makeNvr("Channel Edit NVR");
    auto *channel = new Channel(nvr, QUuid::createUuid(), "Warehouse", 2, {3, 4});
    nvr->addChannel(channel);

    ChannelDialog dialog(nm, nvr, channel);

    QCOMPARE(requireChild<QLineEdit>(&dialog, "nameEdit")->text(), "Warehouse");
    QCOMPARE(requireChild<QSpinBox>(&dialog, "streamsSpin")->value(), 2);
    QCOMPARE(requireChild<QLineEdit>(&dialog, "substreamsEdit")->text(), "3, 4");

    requireChild<QLineEdit>(&dialog, "nameEdit")->setText("Warehouse Updated");
    requireChild<QSpinBox>(&dialog, "streamsSpin")->setValue(2);
    requireChild<QLineEdit>(&dialog, "substreamsEdit")->setText("5, 6");

    acceptAndWait(dialog);

    QCOMPARE(channel->name, "Warehouse Updated");
    QCOMPARE(channel->stream, 2);
    QCOMPARE(channel->substreams, (QList<int>{5, 6}));
    QCOMPARE(channel->status, "Offline");

    delete nvr;
}


QTEST_MAIN(DialogsTest)
#include "tst_dialogs.moc"
