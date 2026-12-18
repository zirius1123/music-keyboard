# My Personal Midi Keyboard

## Components
I made a basic MIDI keyboard. This MIDI keyboard consists of the following:
-  3 LEDs
- 2 Slider Potentiometors
- 1 Rotary Potentiometor
- 6 Switches
- 1 Microcontroller
- 5 Touch Pads
- Some illustrations of halflife, hack club, and gato

## Explaining my PCB
The keyboard is centered around the Waveshare ESP32-S3-Zero. I used JLCPCB for the PCB production. I am using Aliexpress for the components needed.


<img width="852" height="697" alt="Screenshot 2026-10-22 161545" src="https://github.com/user-attachments/assets/0c64039f-b065-4550-a08c-a37ea43d8fe7" />


The image above is of my PCB in the 3d viewer. I layed out the key switches by useing a 3x2 keyboard matrix to save 1 port. I also put the 3 LEDs in a row underneath the switches
Next to the switches is the two sliders and next to that is the Waveshare and the rotary potentiometer. 

## PCB Editor layout

<img width="800" height="682" alt="Screenshot 2026-10-21 221920" src="https://github.com/user-attachments/assets/1e555adb-458a-4c47-a8b3-7e1fef4d0176" />


This is the image of the PCB editor in which I made this.

## Schematic
Created a schematic in Kicad. Used a Waveshare Esp32-s3 zero for my microcontroller and added a 1x5 symbol for the capcitive touch keys
<img width="1680" height="918" alt="Screenshot 2026-12-01 185712" src="https://github.com/user-attachments/assets/22408cf4-7f0d-4a80-8eb6-5b216d5c2182" />


## Code
This is to be worked on.

I created a basic code for the capacitive touch keys and I'll add the matrix and pots later. rought skecth:

<img width="1917" height="980" alt="Screenshot 2026-12-01 185502" src="https://github.com/user-attachments/assets/b033623f-8db4-4d29-aedb-7d672cf509de" />
## Use

This keyboard can run the keys from C, C#, D, D# and F#. I also added the potentiometers to adjust the volumne and the pitch. The keys are there for changing the type of sound that the keyboard makes(hopefully like the electronic music board?). Hopefully i can make the software to run this!

