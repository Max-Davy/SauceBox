# SauceHub
Firmware for the SauceBox, a OpenSauce-themed power station with an integrated breathalyzer that only turns on if the user's BAC is sufficiently elevated. The power station is controlled by a T-piece from the OpenSauce 2026 badge

This repository is a PlatformIO project. To flash the code, simply clone the repository and open it in VSCode with the PlatformIO extension installed, connect your OpenSauce 2026 badge T-Piece into your computer with a USBC cable, navigate to the `PROJECT TASKS` -> `mkrzero` -> `General` section in the PlatformIO tab, and select Upload. The eyes should turn off and the fourth LED in the indicator should turn on, followed by the relay clicking rapidly as the firmware is uploaded. If nothing happens and the PlatformIO console is stuck on Uploading, try clicking the Upload button again. Sometimes the T-piece does not correctly respond to the upload command the first time.

To flash the original firmware back to the T-piece, clone the [original firmware repository](https://github.com/calebmarting/os2026-badge) and follow the same steps above.

# Features
<img width="1546" height="687" alt="image" src="https://github.com/user-attachments/assets/9c3d1679-48d0-4981-891b-186b28e4eb4f" />

# Usage instructions
- When initially connected to power, the device will play a short tone and go through 
	a startup sequence to calibrate the sensor.
- Once initialization is complete, the device will play a second tone and the eyes will illuminate
	indicating it is ready to use.
- The USB charging ports are enabled whenever the device is connected to power.
- The AC outlets are only enabled after the breathalyzer sensor detects sufficiently high 
	blood alcohol content. To enable the outlets, breathe gently into the breathalyzer sensor.*
- The breathalyzer indicator will play a scrolling animation when idle. When a
	breathalyzer attempt is detected, the breathalyzer indicator will switch to displaying
	BAC on a scale from 0 to 5 bars.
- If the level for the attempt is below 5, the device will play a tone and switch back to the
	scrolling animation.
- If the level for the attempt is 5 or above, the AC outlets will be enabled. The device will play a
	tone and the indicator will stay illuminated at level 5.
- To disable the AC outlets, press the Reset button.

- The device may be used as a desk lamp by replacing one of the accessories with the included
	cowboy hat lightbulb


*A breathalyzer attempt may may also be simulated by placing a rag or cotton swab soaked
	in isopropyl alcohol in front of the sensor.
