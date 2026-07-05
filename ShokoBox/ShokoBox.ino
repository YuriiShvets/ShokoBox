#include <Servo.h>

class Serva {
  private:
    Servo servo;
    int closeAngle;
    int openAngle;
    int power;
  public:
    Serva(int pin, int inCloseAngle, int inOpenAngle, int power) {
      servo.attach(pin);
      closeAngle = inCloseAngle;
      openAngle = inOpenAngle;
      this->power = power;
      pinMode(power, OUTPUT);
      digitalWrite(power, false);
    }

    void Open(int delayValue) {
      digitalWrite(power, true);
      delay(10);
      servo.write(openAngle);
      delay(delayValue);
      delay(500);
      digitalWrite(power, false);
    }

    void Close(int delayValue) {
      digitalWrite(power, true);
      delay(10);
      servo.write(closeAngle);
      delay(delayValue);
      delay(500);
      digitalWrite(power, false);
    }
};

class Sensor {
  private:
    int pin;
    boolean state;
    int doorstep;       //поріг спрацювань фільтра
    int numberOfIterations;
    int doorstepValue;  //значення при якому спрацьовує фільтр
  public:
    Sensor(int inPin, int inDoorstep, int inNumberOfIterations, int inDoorstepValue) {
      doorstep = inDoorstep;
      numberOfIterations = inNumberOfIterations;
      doorstepValue = inDoorstepValue;
      pin = inPin;
      pinMode(pin, INPUT);
      state = false;
    }

    void Update() {
      state = filter();
    }

    boolean getState() {
      return state;
    }

    boolean filter() {
      int sum = 0;
        for(int i = 0; i < numberOfIterations; i++)
          if(analogRead(pin) > doorstepValue)
            sum++;
          if(sum > doorstep)
            return true;
          return false;
    }
};

class Motor {
  
  private:
  
    int pluss;
    Sensor *k1;
    Sensor *k2;
    Servo servo;
    
  public: 
  
    Motor(int inPluss, int servoPin, int inSensor1Pin, int inSensor2Pin) {
      pluss = inPluss;
      pinMode(pluss, OUTPUT);
      digitalWrite(pluss, LOW);
      k1 = new Sensor(inSensor1Pin, 600, 750, 150);
      k2 = new Sensor(inSensor2Pin, 600, 750, 150);
      servo.attach(servoPin);
    }

    boolean Open() {
      digitalWrite(pluss, HIGH);
      servo.write(0);
      unsigned long Time = millis();
      do {
        k1->Update();
        k2->Update();
        if(millis() - Time > 20000) {
          servo.write(98);
          digitalWrite(pluss, LOW);
          return false;
        }
      } while(k1->getState() || k2->getState());
      servo.write(98);
      digitalWrite(pluss, LOW);
      return true;
    }

    void hardClose() {
      digitalWrite(pluss, HIGH);
      servo.write(180);
      
      delay(1000);

      servo.write(98);
      digitalWrite(pluss, LOW);
    }

    boolean Close() {
      digitalWrite(pluss, HIGH);
      servo.write(180);
      unsigned long Time = millis();
      do {
        k1->Update();
        k2->Update();
        if(millis() - Time > 20000) {
          servo.write(98);
          digitalWrite(pluss, LOW);
          return false;
        }
      } while(!k1->getState() || !k2->getState());
      servo.write(98);
      digitalWrite(pluss, LOW);
      return true;
    }

    String getStateInString() {
      k1->Update();
      k2->Update();
      if(k1->getState() && k2->getState()) {
       return "Platform is close";    //закрито 
      }
      if(!k1->getState() && !k2->getState()) {
       return "Platform is open";    //відкрито 
      }
      return "Platform is in move"; //в русі
    }

    int getState(){
      k1->Update();
      k2->Update();
      if(k1->getState() && k2->getState()) {
       return 0;    //закрито 
      }
      if(!k1->getState() && !k2->getState()) {
       return 1;    //відкрито 
      }
      return -1; //в русі
    }
};

void setup() {
  delay(1000);
  pinMode(13, OUTPUT);
  digitalWrite(13, false);  //led off
  Serial.begin(9600);
  Motor *motor = new Motor(2, 3, A0, A1);
  Serva *door = new Serva(5, 8, 175, 4);

  if(motor->getState() != 0) {
   door->Open(0);
   motor -> Close(); 
  }
  door->Close(0);

  String oldMotorState = motor->getStateInString();

  Serial.println("Start Arduino Shoko");
  
  while(true) {
    String newMotorState = motor->getStateInString();
    if(!oldMotorState.equals(newMotorState)) {
      Serial.print("State of platform was changed from: ");
      Serial.print(oldMotorState);
      Serial.print(" to: ");
      Serial.println(newMotorState);
      oldMotorState = newMotorState;
    }
    if(Serial.available()) {
      char c = Serial.read();
      if(c == '1') {  //open door
        door->Open(3000);
        Serial.println("Door was open, Ok");
      } else if(c == '2') {  //close door
        door->Close(3000);
        Serial.println("Door was close, Ok");
      } else if(c == '3') {  //dive chocolate
        door->Open(3000);
        Serial.println("Door was open");
        if(motor -> Open()) {
          Serial.println("Platform was open, OK");
          if(motor -> Close()) {
            Serial.println("Platform was close, OK");
            door->Close(3000);
            Serial.println("door was closed");
          }
          else {
            Serial.println("Platform was not closed, ERROR!!!");
            Serial.println("door was not closed");
          }
        }
        else {
          Serial.println("Platform was no open, ERROR!!!");
          Serial.println("Platform was not closed, ERROR!!!");
          Serial.println("door was not closed");
        }
      } else if(c == '4') {  //сheck state
        int val = motor->getState();
        if(val == 0) {
          Serial.println("Platform is close");
        }
        if(val == 1) {
          Serial.println("Platform is open");
        }
        if(val == -1) {
          Serial.println("Platform is in move");
        }
      } else if(c == '5') {  //open platform
        door->Open(0);
        Serial.println("Door was open, Ok");
        if(motor -> Open()) {
          Serial.println("Platform was open, OK");
        }
        else {
          Serial.println("Platform was no open, ERROR!!!");
        }
      } else if(c == '6') {  //close platform
        if(motor -> Close()) {
          Serial.println("Platform was closed, OK");
        }
        else {
          Serial.println("Platform was no closed, ERROR!!!");
        }
      } else if(c == '7') { //hard close platform
        motor -> hardClose();
      } else if(c == 'h') {
        Serial.println("1 - open door");
        Serial.println("2 - close door");
        Serial.println("3 - dive chocolate");
        Serial.println("4 - сheck state");
        Serial.println("5 - open platform");
        Serial.println("6 - close platform");
        Serial.println("7 - hard close platform");
        Serial.println("h - help");
      } else {
        Serial.print("unknown Serial command: \"");
        Serial.print(c);
        Serial.println("\"");
      }
    }
  }
}



void loop() {
}
