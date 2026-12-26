# simple_stylus

<!--todo

What your project is and how to use it
Screenshots of your project’s:
Full 3D assembly
PCB
Schematic or wiring diagram
Anything else you’d like (e.g. a poster, banner or pinout diagram)
For a build submission, also:
Link your demo video
Add images of the final product

add step files and more -->
<img width="1280" height="960" alt="main Large" src="https://github.com/user-attachments/assets/e03648af-b2ab-4fd2-91bc-46aed338de0f" />

[demo videos](https://drive.google.com/drive/folders/1GNkAhbHnt7sgz7uM64w6nom0TpMw2zWg?usp=sharing)

## backstory


I have an old Wacom drawing tablet from my parents, and I thought it was really cool how the thing just plugged into my laptop and added a very polished drawing and note taking capability to it. after just a brief web search, I was intrigued by the tech inside; wireless power and data transfer using my electromagnetism, my favourite Physics topic!! I really wanted to make one that has a screen, since it’s much more intuitive when you can see where you’re drawing directly, but AI warned me that it’s time consuming and expensive to develop analog circuits. As a joke, I told my friends about a brute force approach to digital drawing, using a serial linkage to track a pen’s motion instead…


Then Fallen was announced; a new hackathon from Hack Club, funding any project, and a free trip to Shenzhen! After missing the trip from Fallout, I was really determined to go. I thought my funny idea would be perfect for the time constraints imposed. Unfortunately, I had to lock in for Year 12 exams, and so I had to restrain myself and tell myself that I could work as hard as I wanted to after the exams finished.


And here I am now, with only a little more than a week until the due date, and I’m SO CLOSE to making it, yet so far… anyway, this project gave me insight into the mechanical aspect of engineering, sharpening my CAD skills and teaching me about ball bearings, which I feel will really give me a head-start in Mechatronics at university.


## overview

This project aims to be an interesting new alternative to digital drawing tablets, granting users the freedom to choose any surface to draw on. It uses a serial linkage to track a stylus’ position and orientation. The stylus is detachable and so customisable. Any 6mm shaft can be a stylus! A magnetic rotary sensor at each joint allows the an ESP32 S3 microcontroller to calculate the stylus’ position at any given time. The mechanism has 6dof, allowing free movement of the user's hand. It is programmed in the Arduino framework, using the AS5600 library by Rob Tillaart to read sensors and the Geometry and BasicLinearAlgebra libraries by Tom Stewart to perform calculations. 

<img width="3024" height="4032" alt="IMG_4425" src="https://github.com/user-attachments/assets/5f662118-86f3-4d5a-954b-5481d0b4e5dc" />



THE FOLLOWING HAS NOT BEEN IMPLEMENTED AS OF RIGHT NOW:

To use it:

- Secure the device to a table or other stationary object, with a clamp on the base
- Use the USB-C port to plug into a PC. It should work without needing any drivers.
- Calibrate the device to any desired flat work surface:
  - hold the stylus tip to the top left corner of the desired workspace and press the onboard button
  - move the stylus tip to the bottom right corner and press the button again
  - finally, hold the tip to any other point on the flat surface and press the button one more time.
- (this will define a rectangular work surface of aspect ratio 16:10
- Turning the onboard potentiometer adjusts the stylus’s sensitivity (proximity to the work surface required for operation.

The onboard LED will indicate the stages of operation, blinking different colours to indicate stages of the calibration process and adjusting it's brightness to reflect the sensitivity setting.


Note: This project is currently in a prototype stage, meaning it is heavy, large in size, and may not work well. It is constructed from 3d printed parts, which are not suitable for long-term use.


## 3D files (FreeCAD)


I used this project as a way to improve my CAD skills, and I don't have much experience in FreeCAD, so my file organisation leaves much to be desired. There's a whole bunch of BaseFeatures hidden; ignore these. The good stuff is in the three Part Containers:

<img width="242" height="305" alt="FreeCAD_directory_guide" src="https://github.com/user-attachments/assets/f9a9d876-c382-414b-81d6-62ea5013ec42" />
<img width="209" height="687" alt="Screenshot 2026-12-07 at 8 45 31 am" src="https://github.com/user-attachments/assets/72c168f9-961a-4dd1-9e5f-8d2a6dfa1e6e" />



- parametric_sections contains the initial parametric constructions I made for each part of the arm, which I made in parts.
- assembly_mockup has SimpleCopy bits of each construction in parametric_sections, transformed and merged together, to show the assembly of the arm, minus the metal parts.
  - It's my fault that the parametric model for the base is instead in the assembly_mockup container, just because at the time I wanted to design that last.
  - The SimpleCopy technique means the parts are no longer parametric from this point; changes to variables in Var will only change parametric_sections, not anything else.
- final_parts is a container of each of the parts fused in assembly_mockup, SimpleCopy-ed again, and meant for export. Some minor changes are also made here, mostly little slots and bits that stick out to hold zip ties. The parts here retain some form of positional structure, but the parts' positions have fallen into disarray. That's why I kept the assembly_mockup for your reference.
- sorry for the mesy Step files, I'll clean them up later.

An important note: I used a 0.2mm clearance for my friction fit parts, and even 0.3mm for sliding parts, which was too loose for my Ender 3 V2 Neo. It will take a long time to update the parts, due to the messy CAD, and I will look into doing this in the future. Luckily, most of the design still works, thanks to the clamping screw design that secures collars to D-shaft rods. For now, if I come across any unacceptable slop, I will redesign select parts.

## Hardware

For this project, I used what I had lying around from my past projects, including the perfboard, ESP32 devkit, potentiometer, wire, and 608 ball bearings. I also bought new stuff, including the AS5600 breakout boards, many screws (quite expensive locally), 6mm D-shaft rods, and mini ball bearings.

I learned a lot about how to design shafts and parts that must stay fixed to rotating parts. I got to experiment with preloading bearings and even using wire to hold my build together (drawing on my crochet skills for those slip knots :>) I think it's interesting how my ideas transferred from paper to CAD to irl. I haven't really explored mechanical engineering much, but I imagine it must be something like this.

When you look at the Freecad/STEP mockup assembly, it's pretty self-explanatory, so I'll just provide some pictures just in case<img width="302" height="403" alt="IMG_4266" src="https://github.com/user-attachments/assets/cf10a5de-237e-46ff-ae85-56eb0c8ccf72" />

if you need more details, message me, or watch the demo video for super zoomed in shots of all the parts lol

** some of these parts are older, so you might not find them in the files

the base:

<img width="403" height="302" alt="IMG_4432 (3)" src="https://github.com/user-attachments/assets/bfe00f0c-ebe1-4d08-8212-8d3840f47a04" />
<img width="302" height="403" alt="IMG_4238" src="https://github.com/user-attachments/assets/37bb31a7-aa72-4c90-938f-522bbc5f4e38" />
<img width="302" height="403" alt="IMG_4248" src="https://github.com/user-attachments/assets/ab00baa1-d0db-44e0-9cfa-afe08d3ef610" />


the tip:

<img width="302" height="403" alt="IMG_4272" src="https://github.com/user-attachments/assets/3227ac94-a5a7-462c-8bbd-926a6b45cbf9" />
<img width="302" height="403" alt="IMG_4262" src="https://github.com/user-attachments/assets/266d5002-3127-4e61-a597-d769420d87c5" />
<img width="302" height="403" alt="IMG_4256" src="https://github.com/user-attachments/assets/feb44453-f29e-4302-8a4f-0396f0e360f9" />

I would say that this project was more heavy on the mechanical aspect, as the electronics was just soldering together lots of breakouts and stuff. I did manage to mess up all of the wiring for the controls, which is why the schematic is a bit badly arranged sorry. The sensors are read iteratively, pulsing the clock each time. The video shows the microcontroller running with a 10 ms delay, so even the slow scanning is alright. It's just really jittery...
<img width="1720" height="743" alt="Screenshot 2026-12-07 at 8 31 38 am" src="https://github.com/user-attachments/assets/9d8272a1-6ac2-4322-a27a-187a89f4d98d" />
<img width="302" height="403" alt="IMG_4366" src="https://github.com/user-attachments/assets/8a541618-5a19-4130-84c3-c1bb5dc73e6d" />


## Firmware

I used PlatformIO, which is basically a better way to code using the Arduino framework through VSCode. The language is the same, and the main file is in firmware/src/main.cpp. It works the same as an .ino file, you just need to rename the extension. Required libraries are either listed in firmware/platformio.ini, at the bottom, or located in firmware/lib. One annoying thing to note is that the library I used, Geometry, hasn't been updated, while its dependency doesn't support it anymore. I had to manually install the library files and add them to the repo.

I haven't yet coded the calibration sequence script, but I will be working on that quickly.

