#include <QtTest>
#include <QSignalSpy>
#include "model.h"

class ModelTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    void testDefaultRowColumnCount();
    void testAddDevice();
    void testAddChannel();
    void testRemoveStreamable();
    void testDataAndHeader();
    void testMimeTypesAndMimeData();
    void testById();
    void testByIdForNvrWithChannels();
    void testLoadSave();

private:
    NVR *createTestNvr(const QString &name) const;
    Camera *createTestCamera(const QString &name) const;

    void ensureDriverStub(const QString &deviceKind) const;

    QNetworkAccessManager *nm;
    DeviceModel *model;
};


void ModelTest::initTestCase() {
    QStandardPaths::setTestModeEnabled(true);
    ensureDriverStub(QStringLiteral("NVR"));
    ensureDriverStub(QStringLiteral("camera"));
    nm = new QNetworkAccessManager();
    model = new DeviceModel(nm);
}

void ModelTest::cleanupTestCase() {
    delete model;
    delete nm;
}


void ModelTest::ensureDriverStub(const QString &deviceKind) const {
    const QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString driverDir = QDir(basePath).filePath(QString("drivers/%1").arg(deviceKind));
    QDir().mkpath(driverDir);

    QFile driverFile(QDir(driverDir).filePath("TestDriver.toml"));
    if (!driverFile.exists()) {
        QVERIFY(driverFile.open(QIODevice::WriteOnly | QIODevice::Truncate));
        driverFile.write("# Stub driver\n");
        driverFile.close();
    }
}

NVR *ModelTest::createTestNvr(const QString &name) const {
    auto *nvr = new NVR(name, "127.0.0.1", 554);
    nvr->setDriver(nm, "TestDriver");
    return nvr;
}

Camera *ModelTest::createTestCamera(const QString &name) const {
    auto *camera = new Camera(QUuid::createUuid(), name, "127.0.0.1", 554);
    camera->setDriver(nm, "TestDriver");
    return camera;
}


void ModelTest::testDefaultRowColumnCount() {
    QCOMPARE(model->rowCount(), 0);
    QCOMPARE(model->columnCount(), 3);
}

void ModelTest::testAddDevice() {
    int oldRows = model->rowCount();
    auto *nvr = createTestNvr("TestNVR");
    model->addDevice(nvr);
    QCOMPARE(model->rowCount(), oldRows + 1);
}

void ModelTest::testAddChannel() {
    // TestNVR added in previous test
    QVERIFY(model->rowCount() > 0);
    QModelIndex devIndex = model->index(0, 0);
    auto *nvr = static_cast<NVR*>(devIndex.internalPointer());

    int childRowsBefore = model->rowCount(devIndex);
    auto *channel = new Channel(nvr, QUuid::createUuid(), "Backyard", 1, {1});
    model->addChannel(channel);

    QCOMPARE(model->rowCount(devIndex), childRowsBefore + 1);
    QCOMPARE(model->data(model->index(0, 0, devIndex), Qt::DisplayRole).toString(), "Backyard");
    QCOMPARE(model->data(model->index(0, 1, devIndex), Qt::DisplayRole).toInt(), 1);
}

void ModelTest::testRemoveStreamable() {
    // Streamables added in previous test
    QModelIndex devIndex = model->index(0, 0);
    QModelIndex chIndex = model->index(0, 0, devIndex);

    model->removeStreamable(chIndex);
    QCOMPARE(model->rowCount(devIndex), 0);
    
    model->removeStreamable(devIndex);
    QCOMPARE(model->rowCount(), 0);
}

void ModelTest::testDataAndHeader() {
    QVariant header0 = model->headerData(0, Qt::Horizontal, Qt::DisplayRole);
    QCOMPARE(header0.toString(), "Name");

    QVariant header1 = model->headerData(1, Qt::Horizontal, Qt::DisplayRole);
    QCOMPARE(header1.toString(), "Device");

    QVariant header2 = model->headerData(2, Qt::Horizontal, Qt::DisplayRole);
    QCOMPARE(header2.toString(), "Status");

    auto *camera = createTestCamera("Entrance");
    model->addDevice(camera);

    int row = model->rowCount() - 1;
    QCOMPARE(model->data(model->index(row, 0), Qt::DisplayRole).toString(), "Entrance");
    QCOMPARE(model->data(model->index(row, 1), Qt::DisplayRole).toString(), "TestDriver");
    QCOMPARE(model->data(model->index(row, 2), Qt::DisplayRole).toString(), "Unknown");
}

void ModelTest::testMimeTypesAndMimeData() {
    QStringList types = model->mimeTypes();
    QVERIFY(types.contains("application/vnd.qrv.device-uuid"));

    QVERIFY(model->rowCount() > 0);
    QModelIndexList deviceIndexes;
    for (int c = 0; c < model->columnCount(); ++c)
        deviceIndexes << model->index(0, c);

    auto *deviceMime = model->mimeData(deviceIndexes);
    QVERIFY(deviceMime->hasFormat("application/vnd.qrv.device-uuid"));
    const QByteArray uuidBytes = deviceMime->data("application/vnd.qrv.device-uuid");
    QCOMPARE(QUuid::fromRfc4122(uuidBytes).isNull(), false);
    delete deviceMime;
}

void ModelTest::testById() {
    auto *nvr = createTestNvr("ByIdNVR");
    auto *camera = createTestCamera("ByIdCamera");
    auto *channel = new Channel(nvr, QUuid::createUuid(), "ByIdChannel", 2, {1, 2});
    model->addDevice(nvr);
    model->addDevice(camera);
    model->addChannel(channel);

    QVERIFY(model->byId.contains(nvr->id));
    QVERIFY(model->byId.contains(camera->id));
    QVERIFY(model->byId.contains(channel->id));
    QCOMPARE(model->byId.value(nvr->id)->name, "ByIdNVR");
    QCOMPARE(model->byId.value(camera->id)->name, "ByIdCamera");
    QCOMPARE(model->byId.value(channel->id)->name, "ByIdChannel");
}

void ModelTest::testByIdForNvrWithChannels() {
    auto *nvr = createTestNvr("My NVR");
    auto *channel = new Channel(nvr, QUuid::createUuid(), "Sample channel", 7, {1});
    nvr->addChannel(channel);

    model->addDevice(nvr);

    QVERIFY(model->byId.contains(nvr->id));
    QVERIFY(model->byId.contains(channel->id));
    QCOMPARE(model->byId.value(channel->id)->name, "Sample channel");
}

void ModelTest::testLoadSave() {
    QString tmp = QDir::temp().filePath("qrv_test_devices.json");
    model->save(tmp);

    DeviceModel other(nm);
    other.load(tmp);
    
    QCOMPARE(other.rowCount(), model->rowCount());
    QCOMPARE(
        other.data(other.index(0, 0), Qt::DisplayRole).toString(),
        model->data(model->index(0, 0), Qt::DisplayRole).toString()
    );
}


QTEST_MAIN(ModelTest)
#include "tst_model.moc"
