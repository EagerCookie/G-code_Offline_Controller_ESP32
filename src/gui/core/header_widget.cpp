#include "header_widget.h"

HeaderWidget::HeaderWidget(const Rect& bounds)
    : titleLabel(Rect{static_cast<short>(bounds.x + 34), static_cast<short>(bounds.y + 4), static_cast<short>(80), static_cast<short>(20)}, "", Theme::Text, static_cast<short>(2), Theme::Background),
      grblStateBadge(Rect{static_cast<short>(bounds.x + bounds.width - 142), static_cast<short>(bounds.y + 6), static_cast<short>(44), static_cast<short>(18)}, "OFF", Theme::TextSecondary, static_cast<short>(1), Theme::Background, false),
      sdIcon(Rect{static_cast<short>(bounds.x + bounds.width - 70), static_cast<short>(bounds.y + 6), Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT}, Icons::MicroSd, Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT, Theme::TextSecondary, Theme::Background),
      wifiIcon(Rect{static_cast<short>(bounds.x + bounds.width - 22), static_cast<short>(bounds.y + 6), Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT}, Icons::Wifi, Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT, Theme::TextSecondary, Theme::Background),
      machineIcon(Rect{static_cast<short>(bounds.x + bounds.width - 94), static_cast<short>(bounds.y + 6), Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT}, Icons::MachineDisconnected, Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT, Theme::TextSecondary),
      usbIcon(Rect{static_cast<short>(bounds.x + bounds.width - 46), static_cast<short>(bounds.y + 6), Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT}, Icons::UsbDisconnected, Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT, Theme::TextSecondary),
      consoleButton(Rect{static_cast<short>(bounds.x + 10), static_cast<short>(bounds.y + 4), 22, 22}, Icons::Console, Icons::HEADER_WIDTH, Icons::HEADER_HEIGHT, Theme::Background, Theme::TextSecondary, false)
{
    grblStateBadge.setBadge(Theme::Panel, 6);
}

void HeaderWidget::setTitle(const String& title)
{
    titleLabel.setText(title);
}

void HeaderWidget::setSdStatus(bool ready)
{
    sdIcon.setIcon(ready ? Icons::MicroSd : Icons::NoMicroSd);
    sdIcon.setColor(ready ? Theme::TextSecondary : Theme::Error);
}

void HeaderWidget::setWifiStatus(bool connected)
{
    wifiIcon.setIcon(connected ? Icons::Wifi : Icons::NoWifi);
    wifiIcon.setColor(connected ? Theme::TextSecondary : Theme::Error);
}

void HeaderWidget::setUsbStatus(bool connected)
{
    usbIcon.setIcon(connected ? Icons::UsbConnected : Icons::UsbDisconnected);
    usbIcon.setColor(connected ? Theme::TextSecondary : Theme::Error);
}

void HeaderWidget::setMachineStatus(bool connected)
{
    machineIcon.setIcon(connected ? Icons::MachineConnected : Icons::MachineDisconnected);
    machineIcon.setColor(connected ? Theme::Success : Theme::Error);
}

void HeaderWidget::setGrblState(GrblState state, bool connected)
{
    if (!connected)
    {
        grblStateBadge.setText("OFF");
        grblStateBadge.setColor(Theme::TextSecondary);
        grblStateBadge.setBadge(Theme::Panel, 6);
        return;
    }

    uint16_t bgColor = Theme::JobPanel;
    uint16_t fgColor = Theme::Text;

    switch (state)
    {
        case GrblState::Alarm:
            bgColor = Theme::Error;
            fgColor = Theme::Text;
            break;
        case GrblState::Hold:
        case GrblState::Door:
            bgColor = Theme::Warning;
            fgColor = Theme::TextBlack;
            break;
        case GrblState::Run:
        case GrblState::Home:
            bgColor = Theme::Success;
            fgColor = Theme::TextBlack;
            break;
        default:
            break;
    }

    grblStateBadge.setText(grblStateToString(state));
    grblStateBadge.setColor(fgColor);
    grblStateBadge.setBadge(bgColor, 6);
}

void HeaderWidget::draw(DisplayManager& display)
{
    titleLabel.draw(display);
    grblStateBadge.draw(display);
    sdIcon.draw(display);
    usbIcon.draw(display);
    wifiIcon.draw(display);
    machineIcon.draw(display);
    consoleButton.draw(display);
}

void HeaderWidget::setOnConsolePress(std::function<void()> callback)
{
    consoleButton.setOnPress(callback);
}

bool HeaderWidget::handleTouch(const TouchEvent& event)
{
    return consoleButton.handleTouch(event);
}