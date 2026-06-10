## Assignment 3
Inputs:
Potentiometer
Button
Output:
LED

Have an LED that is normally off. When the potentiometer in voltage divider configuration is below 1.65v, pressing the button should turn the LED on.
When the potentiometer is above 1.65v, the LED should be normally on, and pressing the button should turn it off.

## Assignment 5
Use the board to send serial data (print) to your computer (Coolterm, Putty).

Use the button on board to cycle through 4 different modes.

Mode 0: every second, print the amount of milliseconds since the program started running

Mode 1: Blink the light on board at 1hz, and print every time it changes from off to on or on to off

Mode 2: Blink the light on board at 10hz, and print every time it changes from off to on or on to off

Mode 3: Blink the light at 1hz, and progressively get faster to 10hz, and progressively go back to 1hz.
Print every time it changes from off to on or on to off.

## Assignment 6
Part 1:

Wire up a potentiometer in voltage divider mode, and put it into an analog input pin.
Send a pwm signal to an LED and resistor through a PWM pin, varying the duty cycle as the potentiometer turns to dim and brighten it.
Send a pwm signal to a buzzer through a PWM pin, varying the frequency as the potentiometer turns to make the pitch higher and lower.
*If the noise doesn't sound right, add a filter (resistor and capacitor) to make it smoother

Part 2:
Wire up a 555 timer in astable mode, and put an LED with a resistor on the output.
Choose correct resistor and capacitor values to make the light blink around 1HZ (0.3HZ to 3HZ is fine).

## Assignment 7
Connect an ultrasonic sensor and an LCD to your board.
Read the measurements from the Ultrasonic sensor, and print the distance of the object and the response time onto the LCD.

## Assignment 8
Use a potentiometer to turn a servo motor.
