// Same commands as EC463_1 without the functions: 0 right, 1 left, a stop.
// Pins 7 and 8 give the direction, pin 9 the speed (0 to 255)
void setup(){
  // put your setup code here, to run once:
  pinMode(7, OUTPUT);
  pinMode(8,OUTPUT);
  pinMode(9,OUTPUT);
  Serial.begin(9600);
}

// Reads the commands, each one stays active until the next
void loop() {

  while(Serial.available() > 0){
    char number = (char) Serial.read();

    if(number == '0'){
      digitalWrite(8, HIGH);
      digitalWrite(7, LOW);
      analogWrite(9, 250);
    }

     if(number == '1'){
       digitalWrite(8, LOW);
       digitalWrite(7, HIGH);
       analogWrite(9, 250);
     }

     if(number == 'a'){
       digitalWrite(8, HIGH);
       digitalWrite(7, LOW);
       analogWrite(9, 0);
     }

   }

   delay(500);

 }
