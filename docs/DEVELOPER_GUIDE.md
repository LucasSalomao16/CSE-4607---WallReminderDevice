# Wall Reminder Developer Guide

This is a short guide for anyone who wants to build or change the Wall Reminder firmware. The requests the phone page sends to the Pico are described separately in API.md.

## Building it

The firmware is C++ written with the official Pico C/C++ SDK (version 2.3.1), and it's built with the Raspberry Pi Pico extension for VS Code, which installs the compiler and build tools for you. Before building, copy src/wifi_secrets.example.h to src/wifi_secrets.h and fill in your network name and password. That file is ignored by git, so it never gets committed. Then run "Raspberry Pi Pico: Configure CMake", click Compile, and click Run with the Pico plugged in. Make sure the compile actually succeeds, because if it fails, the old firmware stays on the Pico and your changes won't show up. Any new .cpp file also has to be added to the add_executable list in CMakeLists.txt.

## The hardware

The device is a Raspberry Pi Pico 2 W connected to a 64 by 32 RGB LED matrix (HUB75), an HC-SR501 motion sensor, a small passive buzzer and two push buttons for Done and Snooze. The motion sensor is on GP15, the buzzer on GP14, the Done button on GP16 and the Snooze button on GP17. The LED panel uses GP0 through GP12 for its color, row address, clock, latch and enable lines. The motion sensor runs on 5 volts from VBUS, and the buzzer runs on 3.3 volts. The buttons use the Pico's internal pull up resistors, so a pressed button reads low. The buzzer module is active low, which means it's silent when its pin is held high.

## How the code works

Everything runs in one main loop in src/main.cpp. Each pass, the loop checks the network, the buttons and the motion sensor, and turns whatever happened into an event (motion, done, snooze, or a regular tick). Those events go to the controller in src/core/controller.cpp, which is a state machine with four states. It sits in idle until a reminder is due, moves to armed while it waits for someone to walk by, switches to alerting when motion is detected (playing the alarm and showing the text), and goes to snoozed when Snooze is pressed. Done finishes the reminder, and if nobody responds within 60 seconds, the alarm stops and the device goes back to armed. The loop then applies the controller's outputs to the buzzer and the display. The only interrupt in the program is the motion sensor's, and all it does is set a flag for the loop to read. Nothing in the loop is allowed to wait or sleep, because that would freeze the network.

Reminders are kept in a sorted queue of up to 16 in src/core/reminderqueue.cpp. Whenever the queue changes, it's saved to the last 4 KB sector of the Pico's flash memory, along with the selected alarm song, and it's loaded back at boot.

## The Wi-Fi connection and web server

At startup, the Pico joins the network from wifi_secrets.h and prints its IP address over the serial monitor. The Pico's radio only works with 2.4 GHz WPA2 networks, so campus Wi-Fi won't work. We used an iPhone hotspot, which needs "Maximize Compatibility" turned on and the hotspot screen kept open while the Pico boots.

Once connected, the Pico runs a small web server on port 80, built on the lwIP networking library in src/net/httpserver.cpp. It handles one connection and one request at a time. The routes themselves live in src/net/api.cpp, and they let the phone list, add and delete reminders, press Done or Snooze, and pick an alarm song. Network code runs inside the main loop's Wi-Fi poll, so it has to stay quick. That's why slow work, like writing to flash, is only flagged there and then done by the main loop afterwards.

## The web page

The phone page is a single HTML file, web/index.html, with plain JavaScript and no frameworks. It lets you type a reminder, choose when it's due and whether it repeats, see the upcoming reminders with countdowns, and choose or preview the alarm song. It refreshes from the Pico every three seconds and sends its requests one at a time, since the Pico only handles one connection at a time. The page is built into the firmware as src/net/webpage.h, which is generated from the HTML file. After editing the page, run tools/make_webpage.ps1 to regenerate it, then compile and flash again. While you're working on the page, you can also open the HTML file directly on your laptop, and it will talk to the Pico over the network.

## The display and sound

The reminder text is wrapped into lines of 10 characters and drawn centered on the LED panel, which fits about four lines. Characters the font can't draw, like emoji, show up as question marks. The panel is refreshed by the main loop on every pass, so the loop has to stay fast or the display will flicker. The buzzer is driven with PWM, and the alarm songs, which are defined in src/audio/songs.cpp, are played one note at a time without blocking the loop.

## Known limitations

Saved reminders don't keep their exact times across a reboot, because the Pico has no real clock and measures time from when it last booted. The web server can only serve one client at a time. And the snooze time is currently set to 10 seconds for demos instead of the intended 10 minutes, which you can change in src/core/controller.h.
