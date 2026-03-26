#include <Wire.h>
#define EEPROM_I2C_ADDRESS 0x50

typedef unsigned int uint;

//SDA A4 SCL A5

byte n = 12; //number of addresses used for one record
byte data[12] = {};
bool extracted = false;
uint last_address = 0;

byte readEEPROM(int address)
{
  byte received = 0xFF;
  
  Wire.beginTransmission(EEPROM_I2C_ADDRESS);

  Wire.write((int)(address >> 8));
  Wire.write((int)(address & 0xFF));

  Wire.endTransmission();

  Wire.requestFrom(EEPROM_I2C_ADDRESS, 1);

  received = Wire.read();
  return received;
}

void writeEEPROM(int address, byte val)
{
  Wire.beginTransmission(EEPROM_I2C_ADDRESS);

  Wire.write((int)(address >> 8));  //Most significant byte
  Wire.write((int)(address & 0xFF));//Least significant byte

  Wire.write(val);

  Wire.endTransmission();

  delay(5);
}

void setup()
{
  Serial.begin(9600);
  Wire.begin();
}

void loop()
{
  if (Serial.available() > 0)
  {
    uint cmd = Serial.read();
    Serial.println(cmd);
    if (cmd == 48) //(0) reset
    {
      writeEEPROM(0, 0);
      writeEEPROM(1, 2);
    }
    else if (cmd == 49) //(1) send data
    {
      Serial.println("extracting...");
      byte rVal = readEEPROM(0);
      Serial.println(rVal);
      if (!extracted)
      {
        extracted = true;
        last_address = readEEPROM(0)*255+readEEPROM(1);
        Serial.print("B");
        for (uint i = 2; i < last_address; i+=n) //acquisitions done by n slots batches (n=12)
        {
          for (uint j = 0; j < n; j++)
            data[j] = readEEPROM(i+j);

          /*uint lat1 = readEEPROM(i);
          uint lat2 = readEEPROM(i+1);
          uint lat3 = readEEPROM(i+2);
          uint lat4 = readEEPROM(i+3);
          uint lng1 = readEEPROM(i+4);
          uint lng2 = readEEPROM(i+5);
          uint lng3 = readEEPROM(i+6);
          uint lng4 = readEEPROM(i+7);
          uint month = readEEPROM(i+8);
          uint day = readEEPROM(i+9);
          uint hour = readEEPROM(i+10);
          uint minute = readEEPROM(i+11);*/
          
          double lat = (double) (data[0]*16777216+data[1]*65536+data[2]*256+data[3])/1000000; //explained below
          if (lat > 360000000) lat = 360000000-lat;
          double lng = (double) (data[4]*16777216+data[5]*65536+data[6]*256+data[7])/1000000;
          if (lng > 360) lng = 360-lng;

          //long datetime = dt1*65536+dt2*256+dt3;

          //data passed to android app through Serial port, separated by slashes
          
          Serial.print(lat, 6); //6 decimals
          Serial.print("/");
          Serial.print(lng, 6);
          Serial.print("/");
          Serial.print(data[8]);
          Serial.print("/");
          Serial.print(data[9]);
          Serial.print("/");
          Serial.print(data[10]);
          Serial.print("/");
          Serial.print(data[11]);
          Serial.print("/");
        }

        Serial.print("E"); //comm end
      }
    }
  }
}
