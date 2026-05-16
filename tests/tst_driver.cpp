#include <QtTest>
#include "driver.h"
#include "devices.h"

class DriverTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    void testGetUrlsAndTimestamp();
    void testAuthenticate();
    void testObtainChannelsNormalizesReply();
    void testStatusesAggregation();
    void testDeviceStatus();

private:
    NVR *createNvr(const QString &name, const QString &driverName) const;
    Camera *createCamera(const QString &name, const QString &driverName) const;

    static bool copyFixtureToAppData(const QString &deviceKind, const QString &driverName);

    QNetworkAccessManager *nm = nullptr;
};


void DriverTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(copyFixtureToAppData("NVR", "TestDriver"));
    QVERIFY(copyFixtureToAppData("camera", "TestDriver"));

    nm = new QNetworkAccessManager();
}

void DriverTest::cleanupTestCase()
{
    delete nm;
}


bool DriverTest::copyFixtureToAppData(const QString &deviceKind, const QString &driverName)
{
    const QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString source = QFileInfo(__FILE__).absoluteDir().filePath(driverName + ".toml");
    const QString destination = QDir(basePath).filePath(QString("drivers/%1/%2.toml").arg(deviceKind, driverName));

    QDir().mkpath(QFileInfo(destination).absolutePath());
    QFile::remove(destination);
    return QFile::copy(source, destination);
}

NVR *DriverTest::createNvr(const QString &name, const QString &driverName) const
{
    auto *nvr = new NVR(name, "127.0.0.1", 554, "admin", "secret");
    nvr->setDriver(nm, driverName);
    return nvr;
}

Camera *DriverTest::createCamera(const QString &name, const QString &driverName) const
{
    auto *camera = new Camera(QUuid::createUuid(), name, "127.0.0.1", 554, "admin", "secret");
    camera->setDriver(nm, driverName);
    return camera;
}


void DriverTest::testGetUrlsAndTimestamp()
{
    auto *camera = createCamera("Parking", "TestDriver");

    QCOMPARE(camera->driver->getLiveUrl(2, 3), "rtsp://admin:secret@127.0.0.1/live/2/3");
    QCOMPARE(camera->driver->getPlaybackUrl(4, 5), "rtsp://admin:secret@127.0.0.1/playback/4/5");
    QCOMPARE(camera->driver->getTimestampFormat(), "yyyyMMddHHmmss");

    delete camera;
}

void DriverTest::testAuthenticate()
{
    auto *nvr = createNvr("Office", "TestDriver");
    bool authenticated = false;

    QEventLoop loop;
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    nvr->driver->authenticate([&](bool ok) {
        authenticated = ok;
        loop.quit();
    });
    loop.exec();

    QVERIFY(authenticated);

    delete nvr;
}

void DriverTest::testObtainChannelsNormalizesReply()
{
    auto *nvr = createNvr("Home", "TestDriver");
    jsoncons::json channels;

    QEventLoop loop;
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    nvr->driver->obtainChannels([&](jsoncons::json reply) {
        channels = reply;
        loop.quit();
    });
    loop.exec();

    QVERIFY(channels.is_array());
    QCOMPARE(channels.size(), 3u);

    QCOMPARE(channels[0]["name"].as_string(), "Channel 1");
    QCOMPARE(channels[0]["stream"].as<int>(), 1);
    QCOMPARE(channels[0]["substreams"].size(), 1u);
    QCOMPARE(channels[0]["substreams"][0].as<int>(), 1);

    QCOMPARE(channels[1]["name"].as_string(), "Living Room");
    QCOMPARE(channels[1]["stream"].as<int>(), 7);
    QCOMPARE(channels[1]["substreams"].size(), 2u);
    QCOMPARE(channels[1]["substreams"][0].as<int>(), 2);
    QCOMPARE(channels[1]["substreams"][1].as<int>(), 3);

    QCOMPARE(channels[2]["name"].as_string(), "Garage");
    QCOMPARE(channels[2]["stream"].as<int>(), 9);
    QCOMPARE(channels[2]["substreams"].size(), 2u);
    QCOMPARE(channels[2]["substreams"][0].as<int>(), 1);
    QCOMPARE(channels[2]["substreams"][1].as<int>(), 3);

    delete nvr;
}

void DriverTest::testStatusesAggregation()
{
    auto *nvr = createNvr("Hotel Trivago", "TestDriver");
    nvr->addChannel(new Channel(nvr, QUuid::createUuid(), "Hallway", 1, QList<int>{1}));
    nvr->addChannel(new Channel(nvr, QUuid::createUuid(), "Room 404", 2, QList<int>{1}));
    jsoncons::json statuses;

    QEventLoop loop;
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    nvr->driver->getStatuses([&](jsoncons::json reply) {
        statuses = reply;
        loop.quit();
    });
    loop.exec();

    QVERIFY(statuses.is_object());
    QVERIFY(statuses.contains("1"));
    QVERIFY(statuses.contains("2"));
    QCOMPARE(statuses["1"].as_bool(), true);
    QCOMPARE(statuses["2"].as_bool(), false);

    delete nvr;
}

void DriverTest::testDeviceStatus()
{
    auto *camera = createCamera("Lobby", "TestDriver");
    std::optional<bool> status;

    QEventLoop loop;
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    camera->driver->getStatus(-1, [&](std::optional<bool> reply) {
        status = reply;
        loop.quit();
    });
    loop.exec();

    QVERIFY(status.has_value());
    QCOMPARE(*status, true);

    delete camera;
}


QTEST_MAIN(DriverTest)
#include "tst_driver.moc"
