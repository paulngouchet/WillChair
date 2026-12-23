// Same motor test as EC463_1 with two buttons added: pin 12 turns right, pin 4 turns left, a second press stops.
const int buttonPin = 12;  // the number of the pushbutton pin// the current state of the output pin
int lastButtonState = LOW;   // the previous reading from the input pin
// the following variables are unsigned longs because the time, measured in
// milliseconds, will quickly become a bigger number than can be stored in an int.
unsigned long lastDebounceTime = 0;  // the last time the output pin was toggled
unsigned long debounceDelay = 50;    // the debounce time; increase if the output flickers
// -1 when the motor is stopped by this button, 1 when it is running
int ledState = -1;
const int buttonPin1 = 4;    // the number of the pushbutton pin                // the current reading from the input pin
int lastButtonState1 = LOW;   // the previous reading from the input pin
// the following variables are unsigned longs because the time, measured in
// milliseconds, will quickly become a bigger number than can be stored in an int.
unsigned long lastDebounceTime1 = 0;  // the last time the output pin was toggled
unsigned long debounceDelay1 = 50;    // the debounce time; increase if the output flickers
// Same thing for the left button. The two states do not know each other.
int ledState1 = -1;

// Buttons as inputs, direction and speed pins as outputs
void setup() {
  pinMode(buttonPin, INPUT);
  pinMode(buttonPin1, INPUT);
  // put your setup code here, to run once:
  pinMode(7, OUTPUT);
  pinMode(8,OUTPUT);
  pinMode(9,OUTPUT);
  Serial.begin(9600);
}

// Buttons first, then the commands of the serial port. A press shorter than the 500 ms of the delay can be missed.
void loop() {
  int buttonState = digitalRead(buttonPin);

  if((millis() - lastDebounceTime) > debounceDelay){
    //if the button has been pressed, lets toggle the LED from "off to on" or "on to off"

    if((buttonState == HIGH) && (ledState < 0)){
      Serial.println("it is working ");
      turnRight(); //turn LED on
      ledState = -ledState; //now the LED is on, we need to change the state
      lastDebounceTime = millis(); //set the current time
    }
    else if((buttonState == HIGH) && (ledState > 0)){
      turnOff(); //turn LED off
      ledState = -ledState; //now the LED is off, we need to change the state
      lastDebounceTime = millis(); //set the current time
    }//close if/else

  }

  int buttonState1 = digitalRead(buttonPin1);

  if((millis() - lastDebounceTime1) > debounceDelay1){
    //if the button has been pressed, lets toggle the LED from "off to on" or "on to off"
    if((buttonState1 == HIGH) && (ledState1 < 0)){
      Serial.println("it is working 2 ");
      turnLeft(); //turn LED on
      ledState1 = -ledState1; //now the LED is on, we need to change the state
      lastDebounceTime1 = millis(); //set the current time
    }
    else if((buttonState1 == HIGH) && (ledState1 > 0)){
      turnOff(); //turn LED off
      ledState1 = -ledState1; //now the LED is off, we need to change the state
      lastDebounceTime1 = millis(); //set the current time
    }//close if/else

  }


  while(Serial.available() > 0){
    char number = (char) Serial.read();
    if(number == '0'){
      turnRight();
    }

    if(number == '1'){
      turnLeft();
    }

    if(number == 'a'){
      turnOff();
    }
  }

  delay(500);

}


// Speed 0
void turnOff(){
  digitalWrite(8, HIGH);
  digitalWrite(7, LOW);
  analogWrite(9, 0);
}


// Speed 250 out of 255
void turnRight(){
  digitalWrite(8, HIGH);
  digitalWrite(7, LOW);
  analogWrite(9, 250);
}


// Same speed, other direction
void turnLeft(){
  digitalWrite(8, LOW);
  digitalWrite(7, HIGH);
  analogWrite(9, 250);
}
