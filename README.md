# simple_stylus

todo

What your project is and how to use it
Screenshots of your project’s:
Full 3D assembly
PCB
Schematic or wiring diagram
Anything else you’d like (e.g. a poster, banner or pinout diagram)
For a build submission, also:
Link your demo video
Add images of the final product

add step files and more

backstory


I have an old Wacom drawing tablet from my parents, and I thought it was really cool how the thing just plugged into my laptop and added a very polished drawing and note taking capability to it. after just a brief web search, I was intrigued by the tech inside; wireless power and data transfer using my electromagnetism, my favourite Physics topic!! I really wanted to make one that has a screen, since it’s much more intuitive when you can see where you’re drawing directly, but AI warned me that it’s time consuming and expensive to develop analog circuits. As a joke, I told my friends about a brute force approach to digital drawing, using a serial linkage to track a pen’s motion instead…


Then Fallen was announced; a new hackathon from Hack Club, funding any project, and a free trip to Shenzhen! After missing the trip from Fallout, I was really determined to go. I thought my funny idea would be perfect for the time constraints imposed. Unfortunately, I had to lock in for Year 12 exams, and so I had to restrain myself and tell myself that I could work as hard as I wanted to after the exams finished.


And here I am now, with only a little more than a week until the due date, and I’m SO CLOSE to making it, yet so far… anyway, this project gave me insight into the mechanical aspect of engineering, sharpening my CAD skills and teaching me about ball bearings, which I feel will really give me a head-start in Mechatronics at university.


overview (what it is and how to use)

this project aims to be an alternative to digital drawing tablets, using a serial linkage to track a stylus’ position and orientation. A magnetic rotary sensor at each joint allows the an ESP32 S3 microcontroller in a devkit to calculate the stylus’ movement. it has 6dof, and 5 are tracked (roll of the pen is ignored). the maths and communication is done on an ESP32 S3 microcontroller devkit.

to use it, you anchor the device to a table or other stationary object, with a clamp on the base, then plug the device into any PC supporting styluses over HID, using the ESP32 devkit’s usbc port. you then calibrate by holding the stylus tip to the top left of the desired surface and pressing the onboard button, then holding the tip to the bottom right extremity of the surface and pressing the button again. turning the onboard potentiometer adjusts the stylus’s sensitivity (how close the pen needs to be to the surface to count as in contact). the operation is guided by the devkit’s onboard rgb led, blinking white after calibrating the first corner, to ask for an extremity, and blending from red to purple to indicate sensitivity level as the pot is adjusted.


it is constructed from 3d printed parts as a prototype only


The FreeCAD file


<img width="242" height="305" alt="FreeCAD_directory_guide" src="https://github.com/user-attachments/assets/f9a9d876-c382-414b-81d6-62ea5013ec42" />


I used this project as a way to improve my CAD skills, and I don't have much experience in FreeCAD, so my file organisation leaves much to be desired. There's a whole bunch of BaseFeatures hidden; ignore these. The good stuff is in the three Part Containers:


-  parametric_sections contains the initial parametric constructions I made for each part of the arm, which I made in parts.
-  assembly_mockup has SimpleCopy bits of each construction in parametric_sections, transformed and merged together, to show the assembly of the arm, minus the metal parts.
  - It's my fault that the parametric model for the base is instead in the assembly_mockup container, just because at the time I wanted to design that last.
  - The SimpleCopy technique means the parts are no longer parametric from this point; changes to variables in Var will only change parametric_sections, not anything else.
- final_parts is a container of each of the parts fused in assembly_mockup, SimpleCopy-ed again, and meant for export. Some minor changes are also made here, mostly little slots and bits that stick out to hold zip ties. The parts here retain some form of positional structure, but the parts' positions have fallen into disarray. That's why I kept the assembly_mockup for your reference.


An important note: I used a 0.2mm clearance for my friction fit parts, and even 0.3mm for sliding parts, which is apparently only good for older, hard-to-callibrate printers. My Ender 3 V2 Neo printed these parts loose, so everything wobbles a bit. It would take a long time to update the parts, and I will look into doing this in the future. Luckily, most of the design still works, thanks to the clamping screw design that secures collars to D-shaft rods. For now, if I come across any unacceptable slop, I will use tape and superglue to touch up wobble where necessary in my prototype.


The firmware


I used PlatformIO, which is basically a better way to code using the Arduino framework through VSCode. The language is the same, and the main file is in []. Required libraries are stored in [].

