#pragma once

#include "../../core/rect.h"
#include "../../widgets/panel/panel_widget.h"
#include "../../widgets/label/label_widget.h"
#include "../../widgets/button/button_widget.h"
#include "../../theme.h"

class LoadingModalWidget
{
public:
    LoadingModalWidget(const Rect& screenBounds);

    void show(const String& message, bool cancellable = false);
    void hide();
    bool isVisible() const;
    bool isCancelled() const { return cancelled; }

    void setProgress(uint32_t current, uint32_t total);
    void update();
    void draw(DisplayManager& display);
    bool handleTouch(const TouchEvent& event);

    void requestRedraw() { if (visible) { fullRedraw = true; dirty = true; } }

private:
    Rect screenBounds;
    bool visible = false;
    bool dirty = false;
    bool fullRedraw = true;
    PanelWidget panel;
    LabelWidget messageLabel;
    LabelWidget progressLabel;
    ButtonWidget cancelButton;
    bool cancellable = false;
    bool cancelled = false;
    uint8_t spinnerFrame = 0;
    unsigned long lastSpinnerAt = 0;

    void drawSpinner(DisplayManager& display);
};
