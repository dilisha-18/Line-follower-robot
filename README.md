Line Follower Robot

A two-sensor line follower built on an Arduino UNO. Two IR modules straddle a black tape line, and the robot steers toward whichever sensor sees the line. The track in the demo video has both smooth curves and sharp corners.

Demo video: docs/demo.mp4 (30 s, no audio)

**Hardware**

  Arduino UNO
  L298N dual H-bridge motor driver
  2x IR line sensor modules with a digital output (DO), mounted at the front, one on each side of the line
  2x 5 V DC motors with wheels
  2x 3.7 V Li-ion cells in series (7.4 V nominal, 8.4 V fully charged)

**Wiring**

![Wiring diagram](docs/wiring-diagram.png)

Vector version: docs/wiring-diagram.svg. The power routing is the usual setup for this hardware, so check it against your own build.

Function	UNO pin

Left IR sensor (DO)	D2

Right IR sensor (DO)	D3

L298N ENA (left motor speed, PWM)	D5

L298N IN1	D7

L298N IN2	D8

L298N ENB (right motor speed, PWM)	D6

L298N IN3	D9

L298N IN4	D10

Status LED	D13 (on-board)

Power: battery + to the L298N 12 V terminal, battery - to its GND. With the L298N's 5 V-enable jumper fitted, its 5 V output powers the UNO's 5 V pin and both sensors. All grounds are common. Remove the jumper caps on the ENA and ENB pins, otherwise the motors always run at full speed.

**How it works**

The line runs between the two sensors.
Sensors see	Robot does
Floor, floor	Drives straight
Line, floor (left)	Curves left: left wheel slows, right wheel speeds up
Floor, line (right)	Curves right: right wheel slows, left wheel speeds up
Same side still on the line after 150 ms	Sharp corner: the inner wheel reverses and the robot pivots
Line, line	Drives straight

Sensor polarity: some IR modules output HIGH over a dark line and some output LOW. By default the sketch works this out at power-up, so you don't need to know which yours is. To skip this, set `LINE\\\_POLARITY` to `LINE\\\_IS\\\_HIGH` or `LINE\\\_IS\\\_LOW`.

Using it
Install the Arduino IDE, select Arduino Uno, and upload `firmware/line\\\_follower/line\\\_follower.ino`. No extra libraries are needed.
Place the robot on the track with the line between the two sensors, so both sensors are over the floor.
Switch it on. The status LED blinks for 3 seconds, then stays lit and the robot starts. If the LED flickers instead, the two sensors disagree, so adjust the robot until both are over the floor.
If a wheel spins backwards, swap that motor's two wires or set `LEFT\\\_MOTOR\\\_INVERT` or `RIGHT\\\_MOTOR\\\_INVERT` to `true`.

**Tuning**
All settings are at the top of the sketch.

Setting	What it does

`BASE\\\_SPEED`	Speed when driving straight (PWM 0-255)

`TURN\\\_OUTER`, `TURN\\\_INNER`	Wheel speeds while curving

`PIVOT\\\_OUTER`, `PIVOT\\\_INNER`	Wheel speeds while pivoting at a sharp corner (negative = reverse)

`PIVOT\\\_AFTER\\\_MS`	How long a side sensor must stay on the line before pivoting

`MAX\\\_PWM`	Cap on motor PWM. The motors are 5 V but the battery is 7.4 V, and the L298N only drops about 2 V, so lower it if the motors run hot

`LEFT\\\_MOTOR\\\_INVERT`, `RIGHT\\\_MOTOR\\\_INVERT`	Flip a wheel that spins the wrong way

`DEBUG\\\_SERIAL`	Print sensor states at 115200 baud

Typical first-run fixes: if the robot wobbles on straights, lower `TURN\\\_OUTER`. If it overshoots corners, lower `BASE\\\_SPEED`. If it misses sharp corners, raise `PIVOT\\\_OUTER` or lower `PIVOT\\\_AFTER\\\_MS`.

**Limitations**
  
  With only two sensors, the robot can't tell that it has lost the line. If the line leaves both sensors, it keeps driving straight.
  
  There is no junction or intersection handling. It is built for a single line.
  
  Auto-detecting the sensor polarity needs the robot started with both sensors over the floor.
