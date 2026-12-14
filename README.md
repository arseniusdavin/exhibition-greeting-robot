# Exhibition Greeting Robot

A robot that greets visitors at an exhibition. It waves at people as they come in, and a camera recognises faces and says hello to them by name.

## The two parts

| Folder | Runs on | What it does |
|---|---|---|
| `waving_robot` | Arduino Uno | Waves an arm, and turns it towards a visitor's hand |
| `face_greeter` | Laptop with a webcam | Recognises a face and says "Hello" with the person's name |

The two parts worked side by side as one exhibit. They do not send messages to each other, so you can also run each one alone. The face greeter only speaks to people whose photo was added before. The arm waves for everyone.

## Waving robot

| Part | Pin |
|---|---|
| Left IR sensor | 4 |
| Right IR sensor | 3 |
| Servo | 9 |

It waves at random times while it waits. When a sensor sees a hand, the arm turns to that side. After the hand is gone it rests for 3 seconds, then waves again.

Library: **Servo**.

## Face greeter

1. In the `face_greeter` folder: `pip install -r requirements.txt`. The `face_recognition` package needs `dlib`, which can require CMake and a C++ compiler on Windows.
2. Add one clear photo per person to `known_faces`. The file name becomes the name it says, so `Ana_Putri.jpg` is greeted as "Ana Putri".
3. Run `python face_greeter.py` from the same folder.
4. Press `q` to quit.

It waits 10 seconds before greeting the same person again. Change `TOLERANCE` in the script to make matching stricter (lower) or looser (higher).

## Privacy

Ask people before you use their photo. Git ignores everything in `known_faces`, so photos stay on your computer.

## Status

I cleaned up the code for this repo. The Arduino sketch compiles, but the robot has not been tested on the real hardware since then.

## License

MIT. See [LICENSE](LICENSE).
