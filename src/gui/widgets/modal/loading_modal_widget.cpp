#include "loading_modal_widget.h"
#include "../../../i18n/translations.h"

namespace
{
    Rect dialogBounds(const Rect& screenBounds, bool cancellable)
    {
        constexpr int16_t w = 180;
        int16_t h = cancellable ? 112 : 70;

        return Rect{
            (int16_t)(screenBounds.x + (screenBounds.width - w) / 2),
            (int16_t)(screenBounds.y + (screenBounds.height - h) / 2),
            w, h
        };
    }

    Rect messageLabelBounds(const Rect& screenBounds)
    {
        Rect d = dialogBounds(screenBounds, false);
        return Rect{ (int16_t)(d.x + 12), (int16_t)(d.y + 22), (int16_t)(d.width - 24), 26 };
    }
}

LoadingModalWidget::LoadingModalWidget(const Rect& screenBounds)
    : screenBounds(screenBounds),
      panel(dialogBounds(screenBounds, false), Theme::Panel, 10),
      messageLabel(messageLabelBounds(screenBounds), "", Theme::Text, 2, Theme::Panel),
      progressLabel(Rect{0, 0, 112, 16}, "", Theme::TextSecondary, 1, Theme::Panel, true),
      cancelButton(Rect{0, 0, 88, 26}, tr(StringId::Modal_Cancel))
{
    cancelButton.setOnPress([this]() {
        cancelled = true;
        messageLabel.setText(tr(StringId::App_Cancelling));
        dirty = true;
    });
}

void LoadingModalWidget::show(const String& message, bool canCancel)
{
    cancellable = canCancel;
    cancelled = false;
    fullRedraw = true;
    spinnerFrame = 0;
    lastSpinnerAt = millis();

    Rect dialog = dialogBounds(screenBounds, cancellable);
    panel.setBounds(dialog);
    if (cancellable)
    {
        messageLabel.setBounds(Rect{(int16_t)(dialog.x + 12), (int16_t)(dialog.y + 12), (int16_t)(dialog.width - 24), 20});
        progressLabel.setBounds(Rect{(int16_t)(dialog.x + 54), (int16_t)(dialog.y + 43), 112, 16});
        cancelButton.setBounds(Rect{(int16_t)(dialog.x + (dialog.width - 88) / 2), (int16_t)(dialog.y + 76), 88, 26});
        progressLabel.setText(String(tr(StringId::App_Analyzing)) + "0%");
        cancelButton.setText(tr(StringId::Modal_Cancel));
    }
    else
    {
        messageLabel.setBounds(Rect{(int16_t)(dialog.x + 12), (int16_t)(dialog.y + 22), (int16_t)(dialog.width - 24), 26});
        progressLabel.setText("");
    }

    messageLabel.setText(message);
    visible = true;
    dirty = true;

    panel.invalidate();
    messageLabel.invalidate();
    progressLabel.invalidate();
    cancelButton.invalidate();
}

void LoadingModalWidget::hide() { visible = false; }
bool LoadingModalWidget::isVisible() const { return visible; }

void LoadingModalWidget::setProgress(uint32_t current, uint32_t total)
{
    if (!visible || !cancellable)
        return;

    uint32_t percent = total ? min((uint32_t)100, current * 100UL / total) : 0;
    String text = String(tr(StringId::App_Analyzing)) + String(percent) + "%";
    if (progressLabel.getText() != text)
    {
        progressLabel.setText(text);
        dirty = true;
    }
}

void LoadingModalWidget::update()
{
    if (!visible || !cancellable)
        return;

    if (millis() - lastSpinnerAt >= 120)
    {
        spinnerFrame = (spinnerFrame + 1) % 8;
        lastSpinnerAt = millis();
        dirty = true;
    }
}

void LoadingModalWidget::draw(DisplayManager& display)
{
    if (!visible || !dirty)
        return;

    if (fullRedraw)
    {
        display.fillRect(screenBounds.x, screenBounds.y, screenBounds.width, screenBounds.height, Theme::Border);
        panel.invalidate();
        messageLabel.invalidate();
        progressLabel.invalidate();
        if (cancellable)
            cancelButton.invalidate();
        panel.draw(display);
        fullRedraw = false;
    }

    messageLabel.draw(display);
    if (cancellable)
    {
        // Only clear the spinner's small footprint, rather than the whole
        // display. This keeps the loading dialog stable and flicker-free.
        Rect d = panel.getBounds();
        display.fillRect((int16_t)(d.x + 16), (int16_t)(d.y + 36), 30, 30, Theme::Panel);
        drawSpinner(display);
        progressLabel.draw(display);
        cancelButton.draw(display);
    }

    dirty = false;
}

bool LoadingModalWidget::handleTouch(const TouchEvent& event)
{
    if (visible && cancellable)
    {
        cancelButton.handleTouch(event);
        if (cancelButton.needsRedraw())
            dirty = true;
    }
    return visible;
}

void LoadingModalWidget::drawSpinner(DisplayManager& display)
{
    Rect d = panel.getBounds();
    constexpr int16_t dx[8] = {0, 7, 10, 7, 0, -7, -10, -7};
    constexpr int16_t dy[8] = {-10, -7, 0, 7, 10, 7, 0, -7};
    int16_t cx = d.x + 31;
    int16_t cy = d.y + 51;

    for (uint8_t i = 0; i < 8; ++i)
    {
        uint8_t distance = (i + 8 - spinnerFrame) % 8;
        uint16_t color = distance == 0 ? Theme::Progress : Theme::SidebarBackground;
        display.fillCircle(cx + dx[i], cy + dy[i], distance == 0 ? 4 : 2, color);
    }
}
