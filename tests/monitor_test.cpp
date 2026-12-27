#include "monitors/monitor.hpp"

#include <QElapsedTimer>
#include <QTest>

#include <map>
#include <mutex>

namespace {

/// What the test and the device on its worker thread share.
struct Script {
    std::mutex mutex;
    std::map<Setting, int> values{{Setting::Brightness, 50}, {Setting::Input, 0x0F}};
    std::vector<std::pair<Setting, int>> writes;
    int failures = 0;  ///< So many of the next writes get no answer.
    int delay = 0;     ///< Milliseconds for each write.
    int reads = 0;
    bool silent = false;  ///< Reads get no answer.

    int writeCount() {
        const std::lock_guard lock(mutex);
        return static_cast<int>(writes.size());
    }
};

class ScriptedDevice final : public Device {
public:
    explicit ScriptedDevice(std::shared_ptr<Script> script) : script_(std::move(script)) {}

    DeviceInfo info() const override { return {"ID", "Model", false}; }

    DeviceResult<int> read(Setting setting) override {
        const std::lock_guard lock(script_->mutex);
        ++script_->reads;
        if (script_->silent) return std::unexpected(DeviceError{DeviceError::Kind::NoAnswer, {}});
        const auto found = script_->values.find(setting);
        if (found == script_->values.end()) {
            return std::unexpected(DeviceError{DeviceError::Kind::NotSupported, {}});
        }
        return found->second;
    }

    DeviceResult<void> write(Setting setting, int value) override {
        QThread::msleep(static_cast<unsigned long>(script_->delay));
        const std::lock_guard lock(script_->mutex);
        script_->writes.emplace_back(setting, value);
        if (script_->failures > 0) {
            --script_->failures;
            return std::unexpected(DeviceError{DeviceError::Kind::NoAnswer, {}});
        }
        script_->values[setting] = value;
        return {};
    }

private:
    std::shared_ptr<Script> script_;
};

}  // namespace

class MonitorTest : public QObject {
    Q_OBJECT

    std::shared_ptr<Script> script_;
    std::unique_ptr<Monitor> monitor_;

    int readCount() {
        const std::lock_guard lock(script_->mutex);
        return script_->reads;
    }

private slots:
    void init() {
        script_ = std::make_shared<Script>();
        monitor_ = std::make_unique<Monitor>(std::make_unique<ScriptedDevice>(script_));
        QTRY_COMPARE(monitor_->input()->value(), 0x0F);
    }

    void readsTheSettings() {
        QCOMPARE(monitor_->brightness()->value(), 50);
        QVERIFY(monitor_->brightness()->supported());
        QVERIFY(!monitor_->volume()->supported());
        QCOMPARE(monitor_->problem(), "");
    }

    void neverBlocksAndSkipsOldSliderValues() {
        script_->delay = 100;
        QElapsedTimer timer;
        timer.start();
        for (int value = 1; value <= 100; ++value) monitor_->brightness()->set(value);
        QVERIFY(timer.elapsed() < 50);
        QCOMPARE(monitor_->brightness()->value(), 100);
        QTRY_VERIFY(!monitor_->brightness()->busy());
        QCOMPARE(script_->values[Setting::Brightness], 100);
        QCOMPARE(script_->writeCount(), 2);  // the first and the last
    }

    void triesAgainWithoutBotheringTheUser() {
        script_->failures = 1;
        monitor_->brightness()->set(70);
        QTRY_COMPARE(script_->writeCount(), 1);
        QCOMPARE(monitor_->problem(), "");
        QTRY_COMPARE(script_->writeCount(), 2);
        QTRY_VERIFY(!monitor_->brightness()->busy());
        QCOMPARE(monitor_->brightness()->value(), 70);
        QCOMPARE(monitor_->problem(), "");
    }

    void goesBackToTheRealValueWhenItFails() {
        script_->failures = 2;
        monitor_->brightness()->set(70);
        QTRY_VERIFY(!monitor_->problem().isEmpty());
        QCOMPARE(monitor_->brightness()->value(), 50);
        monitor_->brightness()->set(60);
        QTRY_VERIFY(monitor_->problem().isEmpty());
        QCOMPARE(monitor_->brightness()->value(), 60);
    }

    void noticesAnInputChangedOnTheMonitor() {
        {
            const std::lock_guard lock(script_->mutex);
            script_->values[Setting::Input] = 0x11;
        }
        monitor_->input()->poll();
        QTRY_COMPARE(monitor_->input()->value(), 0x11);
    }

    void doesNotPollTooOften() {
        monitor_->input()->poll();
        QTest::qWait(100);
        const int reads = readCount();
        for (int i = 0; i < 10; ++i) monitor_->input()->poll();
        QTest::qWait(100);
        QCOMPARE(readCount(), reads);
    }

    void waitsWithPollingAfterASwitch() {
        monitor_->input()->set(0x11);
        QTRY_VERIFY(!monitor_->input()->busy());
        const int reads = readCount();
        monitor_->input()->poll();
        QTest::qWait(100);
        QCOMPARE(readCount(), reads);
    }

    void staysQuietWhenAPollFails() {
        const int reads = readCount();
        {
            const std::lock_guard lock(script_->mutex);
            script_->silent = true;
        }
        monitor_->input()->poll();
        QTRY_COMPARE(readCount(), reads + 1);
        QTest::qWait(3500);  // longer than the first retry of a normal read
        QCOMPARE(readCount(), reads + 1);
        QCOMPARE(monitor_->input()->value(), 0x0F);
        QCOMPARE(monitor_->problem(), "");
    }

    void sendsAnInputSwitchOnce() {
        script_->failures = 1;
        monitor_->input()->set(0x11);
        QTRY_VERIFY(!monitor_->problem().isEmpty());
        QTest::qWait(2500);
        QCOMPARE(script_->writeCount(), 1);
    }

    void comesBackAfterTryingAnInput() {
        monitor_->tryInput(0x11, 1);
        QTRY_COMPARE(script_->writeCount(), 1);
        script_->failures = 1;  // the way back must survive a lost command
        QTRY_COMPARE(script_->writeCount(), 3);
        QTRY_VERIFY(!monitor_->input()->busy());
        QCOMPARE(script_->values[Setting::Input], 0x0F);
        QCOMPARE(monitor_->input()->value(), 0x0F);
    }

    void staysWhenTheUserKeepsTheInput() {
        monitor_->tryInput(0x11, 1);
        monitor_->keepInput();
        QTest::qWait(1500);
        QCOMPARE(monitor_->input()->value(), 0x11);
        QCOMPARE(script_->writeCount(), 1);
    }
};

QTEST_GUILESS_MAIN(MonitorTest)
#include "monitor_test.moc"
