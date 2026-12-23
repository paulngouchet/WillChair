# WillChair

Smart Wheelchair

Lead programmer / software architect who helped design with a team the software architecture of a smart wheelchair equipped with a robotic arm that can open doors and operate elevators.

It had 3 components : a computer vision Algorithm built using OpencV, a Full stack web application and an algorithm embedded into an Arduino mega to control the robotic arm, each part communicating with each other through TCP/IP networking requests.

I was in charge of the full stack app using Javascript/ Node Js and the control algorithm using Arduino

## Safety, read this first
The stop logic was rewritten in December 2026 and tested only on a computer, with fake pins and a fake serial port. **It was never tried on the real arm.** Before a person sits in the chair:
1. Put an emergency switch on the power of the motors. No code replaces it.
2. Upload the sketches with the motors disconnected, and look at the pins 4, 5, 7, 8 and 9 with a meter or lights.
3. Connect the arm with nobody in the chair. Try OFF, close the page during a move, and unplug the cable during a move.
4. Measure the real arm and set the biggest angle and distance at the top of `second_deliverable.ino`.
5. Add a resistor to ground on each relay input, because the pins are not controlled while the board starts.

What the code does:
- nothing moves at power on
- OFF stops all the motors, also from the login page and without the password
- the arm stops after 1 second without the server, and the server only talks to it while the page that started the move answers
- a move that is too long, an encoder that does not count, or a second click during a move stops everything
- after a stop, a new command is needed. When the actuator is out, RETRACT comes first

## What is in the folders
| Path | What |
|---|---|
| `second_deliverable/` | final sketch: turns by an angle, extends the actuator, waits, retracts |
| `ArmSafety/` | Arduino library with the moves and the stops, used by every sketch |
| `FixedDistance_final/` | actuator alone, 400 mm out and back |
| `Old_code/` | earlier sketches, rotation motor alone |
| `testwindows/` | tests the link with the computer using the light of the board |
| `communication _Copy.js` | server for `second_deliverable`, asks the vision program for the coordinates |
| `communication.js` | server for the other sketches, sends each click |
| `arm.js`, `vision.js` | common part of the servers, and the call of the vision program |
| `index2.html`, `login.html`, `src/` | pages |
| `dummyTransferData/` | C# program that takes the place of the computer vision, writes a random angle and distance |
| `tests/` | tests of the servers and of the sketches |

The computer vision and the control of the wheels are not in this repository.

## What you need
- Node 20 or newer
- Arduino IDE and an Arduino Mega: motor driver on pins 7, 8 and 9, encoder on pin 2, relays of the actuator on pins 4 and 5
- the Windows computer for `dummyTransferData.exe`
- a C++ compiler, only for the tests

## Install
```
npm install
```
Copy the folder `ArmSafety` in `Documents/Arduino/libraries`, then open `second_deliverable/second_deliverable.ino` and upload it. The upload was not tried.

## Run
```
ARM_PASSWORD="a-long-password" npm start
```
On Windows (not tried): `set ARM_PASSWORD=a-long-password`, then `npm start`. Open http://localhost:3000 and log in. Use `node communication.js` for the other sketches.

| Setting | For | Example |
|---|---|---|
| `ARM_PASSWORD` | password of the page, the server does not start without it | `a-long-password` |
| `ARM_PORT` | serial port, `COM4` when empty | `COM3` |
| `HOST` | `0.0.0.0` to use a phone of the same network, only this computer when empty | `0.0.0.0` |
| `COORDINATE_FILE` | file of the vision program | `coordinate.txt` |
| `VISION_PROGRAM` | the vision program | `dummyTransferData.exe` |

The program `dummyTransferData.exe` of the repository writes in the folder of one computer. Build it again from the C# code, it now writes in the folder where it is started. This build was not tried.

## Tests
```
npm test
```
It needs no Arduino. The servers and the sketches run together, with a fake board that has a clock, pins, an encoder and an actuator.

## How it works
```
RIGHT on the page -> server -> vision program writes "218split191" in coordinate.txt
  -> server -> serial port -> turns by 218 degrees -> 15 s -> extends by 191 mm -> 15 s -> retracts
```
The encoder gives 8400 pulses per turn. The actuator has no encoder, its position comes from the time, 30 mm per second.

## Known limits
- The arm goes a little past the angle by its inertia, there is no slowing down.
- The final sketch only turns right, so LEFT is refused.
- After a power on the position of the actuator is not known, RETRACT moves it by 3 cm per click.
- A button of `EC463_1button` or `complex_new` with a cut wire can be read as pressed.

## State
Senior design project of 2018, not in use.
