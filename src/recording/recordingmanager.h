#pragma once

#include <QObject>
#include <QString>
#include <memory>

#include "control/controlobject.h"
#include "preferences/usersettings.h"

class EngineMixer;
class ControlIndicator;
class ControlPushButton;
class ControlProxy;
class QDateTime;

/// The RecordingManager is a central class and manages
/// the recording feature of Mixxx.
///
/// There is exactly one instance of this class
///
/// All methods in this class are thread-safe
///
/// Note: The RecordingManager lives in the GUI thread
class RecordingManager : public QObject {
    Q_OBJECT
  public:
    RecordingManager(UserSettingsPointer pConfig, EngineMixer* pEngine);
    ~RecordingManager() override = default;

    // This will try to start recording. If successful, slotIsRecording will be
    // called and a signal isRecording will be emitted.
    // The method computes the filename based on date/time information.
    void startRecording();
    void stopRecording();
    bool isRecordingActive() const;
    // Starts watching all decks' play state so that, when the "auto record"
    // option is enabled, recording starts as soon as any deck begins playing.
    // Must be called after PlayerManager has created the decks (and the
    // [App],num_decks control), since RecordingManager is constructed earlier.
    void setupDeckPlayMonitoring();
    void setRecordingDir();
    QString& getRecordingDir();
    // Returns the currently recording file
    const QString& getRecordingFile() const;
    const QString& getRecordingLocation() const;

  signals:
    // Emits the cumulative number of bytes currently recorded.
    void bytesRecorded(int);
    void isRecording(bool);
    void durationRecorded(const QString&);

  public slots:
    void slotIsRecording(bool recording, bool error);
    void slotBytesRecorded(int);
    void slotDurationRecorded(quint64);
    void slotSetRecording(bool recording);
    void slotToggleRecording(double value);

  private slots:
    // Called when decks are added/removed; (re)connects per-deck play monitoring.
    void slotNumDecksChanged(double dNumDecks);
    // Called when any monitored deck's play state changes.
    void slotDeckPlayChanged(double value);
    // Called when the auto-record option is toggled (updates the armed/blink state).
    void slotAutoRecordEnabledChanged(double value);

  private:
    QString formatDateTimeForFilename(const QDateTime& dateTime) const;
    // Drives the blink-capable [Recording],status_indicator control:
    // solid while recording, blinking while armed (auto-record on, not yet
    // recording), off otherwise.
    void updateAutoRecordIndicator();
    // slotBytesRecorded just noticed that recording must be interrupted
    // to split the file. The nth filename will follow the date/time
    // name of the first split but with a suffix.
    void splitContinueRecording();
    void warnFreespace();
    std::unique_ptr<ControlObject> m_pCoRecStatus;
    // Blink-capable display mirror of the recording state, bound by skins' record
    // button. Kept separate from m_pCoRecStatus so blinking never reaches the
    // EngineRecord state machine that polls [Recording],status.
    std::unique_ptr<ControlIndicator> m_pCoRecStatusIndicator;
    // Persistent on/off preference for auto-start recording (default off).
    std::unique_ptr<ControlObject> m_pAutoRecordEnabled;
    std::unique_ptr<ControlPushButton> m_pToggleRecording;
    // Tracks [App],num_decks so per-deck play proxies are created for added decks.
    std::unique_ptr<ControlProxy> m_pNumDecks;
    int m_iNumConfiguredDecks;
    bool m_bAutoRecordEnabled;

    quint64 getFileSplitSize(const QString& fileSizeStr);
    unsigned int getFileSplitSeconds(const QString& fileSizeStr);
    qint64 getFreeSpace();

    UserSettingsPointer m_pConfig;
    QString m_recordingDir;
    // the base file
    QString m_recording_base_file;
    // filename without path
    QString m_recordingFile;
    // Absolute file
    QString m_recordingLocation;

    bool m_bRecording;
    bool m_dfSilence;
    qint64 m_dfCounter;

    // will be a very large number
    quint64 m_iNumberOfBytesRecorded;
    quint64 m_iNumberOfBytesRecordedSplit;
    quint64 m_split_size;
    unsigned int m_split_time;
    int m_iNumberSplits;
    unsigned int m_secondsRecorded;
    unsigned int m_secondsRecordedSplit;
    QString getRecordedDurationStr(unsigned int duration);
};
