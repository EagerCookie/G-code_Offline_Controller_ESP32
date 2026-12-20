#pragma once

#include <Arduino.h>
#include <functional>

#include "../../core/rect.h"
#include "../../widgets/panel/panel_widget.h"
#include "../../widgets/text_area/text_area_widget.h"
#include "../../widgets/button/button_widget.h"
#include "../../theme.h"

class ConfirmModalWidget
{
public:
    using ConfirmCallback = std::function<void()>;

    ConfirmModalWidget(const Rect& screenBounds);

    void show(DisplayManager& display, const String& message);
    // File opening needs a third choice: normal analysis, fast open, or cancel.
    void showFileOptions(DisplayManager& display, const String& message);
    void hide();
    bool isVisible() const;

    void draw(DisplayManager& display);
    bool handleTouch(const TouchEvent& event);

    void setOnConfirm(ConfirmCallback callback);
    void setOnCancel(ConfirmCallback callback);
    void setOnQuick(ConfirmCallback callback);

    void requestRedraw() { if (visible) dirty = true; }

private:
    Rect screenBounds;
    bool visible = false;
    bool dirty = false;

    PanelWidget panel;
    TextAreaWidget messageArea; 
    ButtonWidget yesButton;
    ButtonWidget quickButton;
    ButtonWidget noButton;
    bool hasQuickOption = false;

    ConfirmCallback onConfirm;
    ConfirmCallback onCancel;
    ConfirmCallback onQuick;
};
