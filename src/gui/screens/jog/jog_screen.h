#pragma once

#include "../../core/screen.h"
#include "../../theme.h"
#include "../../widgets/label/label_widget.h"
#include "../../widgets/button/button_widget.h"
#include "../../widgets/numeric_pad/numeric_pad_modal_widget.h"
#include "../../../machine/grbl_controller.h"
#include "../../../app/app_settings_manager.h"

class JogScreen : public IScreen
{
public:
    JogScreen(GrblController& grblController, AppSettingsManager& appSettingsManager);

    void onEnter() override;
    void update() override;

    bool isNumericPadVisible() const { return numericPad.isVisible(); }
    void drawNumericPad(DisplayManager& display) { numericPad.draw(display); }
    bool handleNumericPadTouch(const TouchEvent& event) { return numericPad.handleTouch(event); }
    void requestModalsRedraw() { numericPad.requestRedraw(); }

private:
    GrblController& grbl;
    AppSettingsManager& appSettings;

    LabelWidget stepLabel;
    ButtonWidget step01Button, step1Button, step10Button;

    ButtonWidget xPlusButton, xMinusButton;
    ButtonWidget yPlusButton, yMinusButton;
    ButtonWidget zPlusButton, zMinusButton;

    ButtonWidget homeButton;
    ButtonWidget setXZeroButton, setYZeroButton, setZZeroButton;
    ButtonWidget probeZButton;
    ButtonWidget unlockMachineButton;
    ButtonWidget resetButton;
    ButtonWidget feedButton;
    ButtonWidget goZeroButton;

    NumericPadModalWidget numericPad;

    float jogStep = 1.0f;
    int lastDisplayedFeed = -1;
    bool waitingForProbeZero = false;

    void selectStep(float step, ButtonWidget* selectedButton);
    void syncFeedButton();
};