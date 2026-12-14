# Wall Reminder Device

This is our final project for CSE 4607 (Embedded Computing Systems) at WashU, built by Lucas Salomão and Samantha Nelson.

The Wall Reminder is a small device that hangs on the wall next to a doorway. You set reminders from your phone, and when one comes due, the device doesn't start beeping into an empty room. Instead, it waits quietly until its motion sensor sees someone walk past. Then it plays an alarm song on its buzzer and shows the reminder text on an LED matrix, so the person walking out the door actually sees it.

From there you have two choices. Pressing Done clears the reminder, or moves it to its next day or week if it repeats. Pressing Snooze silences it for a while, and it comes back on its own afterwards. If nobody presses anything for a minute, the device stops ringing and waits for the next person to walk by. You can press Done and Snooze on the device itself or from the phone page.

Everything runs on a single Raspberry Pi Pico 2 W. The Pico reads the motion sensor and the buttons, drives the display and the buzzer, and also runs a small web server. That server hosts the phone page and a simple JSON API behind it. Reminders and your choice of alarm song are saved to the Pico's flash memory, so they survive being unplugged.

## Getting started

First, install VS Code with the official Raspberry Pi Pico extension. The extension downloads the Pico SDK (version 2.3.1), the compiler, CMake and Ninja for you.

Next, make a copy of src/wifi_secrets.example.h, name the copy src/wifi_secrets.h, and type in your network's name and password. The network has to be a normal 2.4 GHz WPA2 network, such as a phone hotspot. This file is ignored by git on purpose, so your password never ends up on GitHub.

Then open the project folder in VS Code, run the "Raspberry Pi Pico: Configure CMake" command, and click Compile followed by Run with the Pico plugged in over USB. Once it boots, open the serial monitor. After a couple of seconds the Pico prints its IP address. Type that address into the browser on a phone that's on the same network, and the reminder page should come up.

## Where to read more

The developer guide (docs/DEVELOPER_GUIDE.md) is the main document. It walks through the build setup, the hardware and wiring, how the code is organized, the state machine at the center of it, each part of the firmware, how to test it, how to add features, common problems, and the limitations we know about.

The API reference (docs/API.md) describes every request the phone page sends to the Pico, which is also handy if you want to test the device with curl.

## How the code is organized

The firmware lives in the src folder. The file src/main.cpp ties everything together: it starts the hardware, runs the main loop, turns inputs into events for the state machine, and drives the outputs. The src/core folder holds the state machine, the reminder queue and the flash storage. The src/drivers folder has the code for the motion sensor, buttons, buzzer, melody player and Wi-Fi. The src/net folder contains the web server, the request parser, the API routes and the generated web page. The src/display folder drives the LED panel and handles fonts and text layout, and src/audio holds the alarm songs.

Outside of src, the phone page's source is web/index.html, and tools/make_webpage.ps1 is the script that turns that page into code the firmware can serve.
