#include "buzzer.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include <cstdint>

// static = only visible inside this file
static uint buzzerPin;
static uint buzzerSlice;
static uint16_t buzzerWrap;
static uint buzzerFreq;              // the init frequency, used by buzzerSet(true)
static constexpr float DIV = 64.0f;  // clk_sys 150 MHz / 64 = ~2.34 MHz PWM counter

void buzzerInit(uint pin, uint freqHz) {
    buzzerPin = pin;
    buzzerFreq = freqHz;
    gpio_set_function(buzzerPin, GPIO_FUNC_PWM);
    buzzerSlice = pwm_gpio_to_slice_num(buzzerPin);
    pwm_set_clkdiv(buzzerSlice, DIV);

    buzzerTone(0); // start silent
    pwm_set_enabled(buzzerSlice, true);
}

void buzzerTone(uint freqHz) {
    if (freqHz == 0) {
        // Level above wrap = pin always HIGH = silent (module is active-low).
        pwm_set_gpio_level(buzzerPin, buzzerWrap + 1);
        return;
    }
    // PWM counter runs at clk_sys / DIV and wraps every (wrap + 1) counts,
    // so the output frequency is clk_sys / DIV / (wrap + 1).
    // wrap must stay below 65535 so that wrap + 1 above still fits in 16 bits:
    // at 150 MHz that holds for anything above ~36 Hz.
    uint32_t wrap = (uint32_t)(clock_get_hz(clk_sys) / DIV / freqHz) - 1;
    if (wrap > 65000) wrap = 65000;
    buzzerWrap = (uint16_t)wrap;
    pwm_set_wrap(buzzerSlice, buzzerWrap);
    pwm_set_gpio_level(buzzerPin, buzzerWrap / 2);   // 50% duty = square wave = tone
}

void buzzerSet(bool on) {
    buzzerTone(on ? buzzerFreq : 0);
}