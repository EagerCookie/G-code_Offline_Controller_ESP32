#include "home_screen.h"
#include "../../../i18n/translations.h"

static constexpr int16_t CONTENT_X = 60;

HomeScreen::HomeScreen(GrblController& grblController)
    : grbl(grblController),
      statusBadge(Rect{CONTENT_X + 170, 34, 80, 22}, tr(StringId::Home_Ready), Theme::Background, 2),
      jobPanel(Rect{CONTENT_X + 8, 34, 150, 200}, Theme::Panel, 10),
      jobCaption(Rect{CONTENT_X + 15, 35, 130, 16}, tr(StringId::Home_InProgress), Theme::TextSecondary, 1, Theme::Panel, false),
      jobFilename(Rect{CONTENT_X + 15, 49, 130, 20}, tr(StringId::Home_NoFile), Theme::Text, 2, Theme::Panel, true),
      jobProgress(Rect{CONTENT_X + 15, 156, 130, 10}, Theme::JobPanel, Theme::Progress),
      jobProgressText(Rect{CONTENT_X + 15, 142, 90, 14}, "0 / 0", Theme::TextSecondary, 1, Theme::Panel, false),
      jobProgressPercentage(Rect{CONTENT_X + 115, 168, 40, 14}, "0%", Theme::TextSecondary, 1, Theme::Panel, false),
      elapsedTimeLabel(Rect{CONTENT_X + 15, 168, 90, 14}, "00:00:00", Theme::TextSecondary, 1, Theme::Panel, false),

      xyzPanel(Rect{CONTENT_X + 170, 62, 80, 136}, Theme::Panel, 10),
      labelX(Rect{CONTENT_X + 178, 68, 14, 14}, "x", Theme::TextSecondary, 1, Theme::Panel, false),
      valueX(Rect{CONTENT_X + 178, 80, 64, 16}, "0.000", Theme::Text, 2, Theme::Panel, false),
      secX(Rect{CONTENT_X + 192, 68, 56, 12}, "M:0.0", Theme::TextSecondary, 1, Theme::Panel, false),
      labelY(Rect{CONTENT_X + 178, 100, 14, 14}, "y", Theme::TextSecondary, 1, Theme::Panel, false),
      valueY(Rect{CONTENT_X + 178, 112, 64, 16}, "0.000", Theme::Text, 2, Theme::Panel, false),
      secY(Rect{CONTENT_X + 192, 100, 56, 12}, "M:0.0", Theme::TextSecondary, 1, Theme::Panel, false),
      labelZ(Rect{CONTENT_X + 178, 132, 14, 14}, "z", Theme::TextSecondary, 1, Theme::Panel, false),
      valueZ(Rect{CONTENT_X + 178, 144, 64, 16}, "0.000", Theme::Text, 2, Theme::Panel, false),
      secZ(Rect{CONTENT_X + 192, 132, 56, 12}, "M:0.0", Theme::TextSecondary, 1, Theme::Panel, false),
      labelS(Rect{CONTENT_X + 178, 164, 30, 14}, tr(StringId::Home_Speed), Theme::TextSecondary, 1, Theme::Panel, false),
      valueS(Rect{CONTENT_X + 178, 176, 64, 16}, "0", Theme::Text, 2, Theme::Panel, false),

      powerLabel(Rect{CONTENT_X + 170, 200, 60, 16}, tr(StringId::Home_Power), Theme::TextSecondary, 1, Theme::Background, false),
      powerBar(Rect{CONTENT_X + 170, 216, 80, 8}, Theme::JobPanel, Theme::Progress),

      gcodePreview(
          Rect{CONTENT_X + 18, 70, 130, 70},
          Theme::Background,
          Theme::TextSecondary,
          Theme::Text),

      playPauseButton(
          Rect{CONTENT_X + 14, 188, 40, 40},
          Icons::Play, Icons::PLAYBACK_WIDTH, Icons::PLAYBACK_HEIGHT,
          Theme::ButtonPlayBackground,
          Theme::Text),

      stopButton(
          Rect{CONTENT_X + 62, 188, 40, 40},
          Icons::Stop, Icons::PLAYBACK_WIDTH, Icons::PLAYBACK_HEIGHT,
          Theme::ButtonStopBackground,
          Theme::Text),

        framingButton(
              Rect{CONTENT_X + 110, 188, 40, 40},
              Icons::Framing, Icons::PLAYBACK_WIDTH, Icons::PLAYBACK_HEIGHT,
              Theme::ButtonPlayBackground,
              Theme::Text)
{
    statusBadge.setBadge(Theme::Progress, 11);

    playPauseButton.setOnPress([this]()
                               { if (onPlayPause) onPlayPause(); });
    stopButton.setOnPress([this]()
                          { if (onStop) onStop(); });
    framingButton.setOnPress([this]()
                             { if (onFraming) onFraming(); });

    // Order = z-order of drawing and touch priority
    widgets = {
        &jobPanel, &xyzPanel, &statusBadge,
        &jobCaption, &jobFilename, &jobProgressPercentage,
        &gcodePreview,
        &jobProgress, &jobProgressText,
        &labelX, &valueX, &secX, &labelY, &valueY, &secY, &labelZ, &valueZ, &secZ, &labelS, &valueS, &elapsedTimeLabel,
        &powerLabel, &powerBar,
        &playPauseButton, &stopButton, &framingButton};
}

void HomeScreen::loadJob(IStorageDriver& driver, const String& path, bool previewEnabled, bool framingEnabled)
{
    int lastSlash = path.lastIndexOf('/');
    String filename = (lastSlash >= 0) ? path.substring(lastSlash + 1) : path;

    gcodePreview.clearPath();
    gcodePreview.setDisabledMessage(!previewEnabled);

    if (framingEnabled)
    {
        GCodeFileInfo info = GCodeFileAnalyzer::analyze(driver, path, previewEnabled);

        if (!info.valid)
        {
            jobFilename.setText("Archivo invalido");
            projectBoundsValid = false;
            return;
        }

        jobFilename.setText(filename);
        totalLines = info.totalLines;
        currentLine = 0;

        projectMinX = info.minX;
        projectMinY = info.minY;
        projectMaxX = info.maxX;
        projectMaxY = info.maxY;
        projectBoundsValid = true;

        if (previewEnabled)
        {
            gcodePreview.setProjectBounds(info.minX, info.minY, info.maxX, info.maxY);

            // The analyzer sampled these points while calculating the bounds,
            // avoiding a second complete read of the storage medium.
            for (const auto& pt : info.previewPoints)
                gcodePreview.addPoint(pt.x, pt.y);
        }
    }
    else
    {
        jobFilename.setText(filename);
        // With framing and preview disabled there is no need to inspect the
        // file before starting it.  Counting lines here required a complete
        // extra read and delayed opening on both SD and USB media.  A zero
        // total means that percentage progress is unavailable for this job.
        totalLines = 0;
        currentLine = 0;

        projectBoundsValid = false;
        gcodePreview.setDisabledMessage(true);
    }

    gcodePreview.setProgress(0);

    jobProgress.setValue(0);
    jobProgressText.setText(totalLines ? "0 / " + String(totalLines) : "0 / ?");
    jobProgressPercentage.setText(totalLines ? "0%" : "--");
}
void HomeScreen::setOnPlayPause(ActionCallback callback) { onPlayPause = callback; }
void HomeScreen::setOnFraming(ActionCallback callback) { onFraming = callback; }
void HomeScreen::setOnStop(ActionCallback callback) { onStop = callback; }

float HomeScreen::getProjectMinX() const { return projectMinX; }
float HomeScreen::getProjectMinY() const { return projectMinY; }
float HomeScreen::getProjectMaxX() const { return projectMaxX; }
float HomeScreen::getProjectMaxY() const { return projectMaxY; }

String HomeScreen::getFilename() const { return jobFilename.getText(); }

uint32_t HomeScreen::getTotalLines() const { return totalLines; }

namespace
{
    String formatElapsed(unsigned long totalSeconds)
    {
        unsigned long h = totalSeconds / 3600;
        unsigned long m = (totalSeconds % 3600) / 60;
        unsigned long s = totalSeconds % 60;

        char buf[16];
        snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", h, m, s);
        return String(buf);
    }
}

bool HomeScreen::handleTouch(const TouchEvent& event)
{
    if (IScreen::handleTouch(event))
        return true;

    if (event.type == TouchType::Pressed && xyzPanel.getBounds().contains(event.point.x, event.point.y))
    {
        showMachinePrimary = !showMachinePrimary;
        refreshCoordLabels();
        return true;
    }

    return false;
}

void HomeScreen::refreshCoordLabels()
{
    if (showMachinePrimary)
    {
        labelX.setText("X"); labelX.setColor(Theme::Progress);
        labelY.setText("Y"); labelY.setColor(Theme::Progress);
        labelZ.setText("Z"); labelZ.setColor(Theme::Progress);

        valueX.setText(String(lastStatus.mx, 3));
        valueY.setText(String(lastStatus.my, 3));
        valueZ.setText(String(lastStatus.mz, 3));

        secX.setText("w:" + String(lastStatus.x, 1));
        secY.setText("w:" + String(lastStatus.y, 1));
        secZ.setText("w:" + String(lastStatus.z, 1));
    }
    else
    {
        labelX.setText("x"); labelX.setColor(Theme::TextSecondary);
        labelY.setText("y"); labelY.setColor(Theme::TextSecondary);
        labelZ.setText("z"); labelZ.setColor(Theme::TextSecondary);

        valueX.setText(String(lastStatus.x, 3));
        valueY.setText(String(lastStatus.y, 3));
        valueZ.setText(String(lastStatus.z, 3));

        secX.setText("M:" + String(lastStatus.mx, 1));
        secY.setText("M:" + String(lastStatus.my, 1));
        secZ.setText("M:" + String(lastStatus.mz, 1));
    }
}

void HomeScreen::updateMachineState(JobState jobState, const GrblStatus &status, uint32_t currentLine, uint32_t totalLinesParam, unsigned long elapsedSeconds, size_t filePosition, size_t fileSize, bool framingRunning, bool framingPaused)
{
    lastStatus = status;
    refreshCoordLabels();
    valueS.setText(String((int)status.feedRate));
    elapsedTimeLabel.setText(formatElapsed(elapsedSeconds));

    float powerPercent = constrain(status.spindleSpeed / grbl.getMaxSpindleSpeed() * 100.0f, 0.0f, 100.0f);
    powerBar.setValue(powerPercent);

    gcodePreview.setCursor(status.x, status.y);

    String stateText;
    uint16_t stateColor;

    switch (jobState)
    {
    case JobState::Running:
        stateText = tr(StringId::Home_Running);
        stateColor = Theme::Success;
        playPauseButton.setIcon(Icons::Pause);
        break;
    case JobState::Paused:
        stateText = tr(StringId::Home_Paused);
        stateColor = Theme::Warning;
        playPauseButton.setIcon(Icons::Play);
        break;
    case JobState::Completed:
        stateText = tr(StringId::Home_Completed);
        stateColor = Theme::Progress;
        playPauseButton.setIcon(Icons::Play);
        break;
    case JobState::Error:
        stateText = tr(StringId::Home_Error);
        stateColor = Theme::Error;
        playPauseButton.setIcon(Icons::Play);
        break;
    default:
        stateText = tr(StringId::Home_Ready);
        stateColor = Theme::TextSecondary;
        playPauseButton.setIcon(Icons::Play);
        break;
    }

    if (framingRunning && jobState != JobState::Running && jobState != JobState::Paused)
    {
        if (framingPaused)
        {
            stateText = tr(StringId::Home_Paused);
            stateColor = Theme::Warning;
            playPauseButton.setIcon(Icons::Play);
        }
        else
        {
            stateText = "FRAMING";
            stateColor = Theme::Progress;
            playPauseButton.setIcon(Icons::Pause);
        }
    }

    if (grbl.getConnectionState() == GrblConnectionState::Connected && status.state == GrblState::Alarm)
    {
        stateText = grblStateToString(GrblState::Alarm);
        stateColor = Theme::Error;
    }

    statusBadge.setText(stateText);
    statusBadge.setBadge(stateColor, 11);

    if (totalLinesParam > 0)
    {
        float percent = (float)currentLine * 100.0f / (float)totalLinesParam;

        jobProgress.setValue(percent);
        jobProgressText.setText(String(currentLine) + " / " + String(totalLinesParam));
        jobProgressPercentage.setText(String((int)percent) + "%");

        gcodePreview.setProgress(percent);
    }
    else
    {
        // Quick mode without pre-scanning (calculates based on bytes read)
        float percent = 0.0f;
        if (fileSize > 0)
        {
            percent = (float)filePosition * 100.0f / (float)fileSize;
            percent = constrain(percent, 0.0f, 100.0f);
        }
        jobProgress.setValue(percent);
        jobProgressText.setText(String(currentLine) + " / ?");
        jobProgressPercentage.setText(String((int)percent) + "%");
    }
}

bool HomeScreen::hasValidProjectBounds() const { return projectBoundsValid; }
