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
