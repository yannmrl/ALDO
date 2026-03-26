#include <TinyGPS++.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#define EEPROM_I2C_ADDRESS 0x50

typedef unsigned int uint;

//SDA A4 SCL A5

byte rx = 3;
byte tx = 4;
byte resetPin = 5;
uint last_address = 0;
uint max_address = 65535;
byte n = 12; //number of addresses used for one record
byte data[12] = {};
bool written = false;

TinyGPSPlus gps;
SoftwareSerial ss(rx, tx);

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
  digitalWrite(resetPin, LOW);
  pinMode(resetPin, OUTPUT);
  ss.begin(9600);
  Wire.begin();
}

void loop()
{
  last_address = readEEPROM(0)*255+readEEPROM(1);
  if (last_address >= max_address-n) return;
  if (ss.available() > 0)
  {
    gps.encode(ss.read());
    if (gps.location.isUpdated())
    {
      long lat = (long) (gps.location.lat()*1000000); // [-90 000 000, 90 000 000] casting float to long int
      long lng = (long) (gps.location.lng()*1000000); // [-180 000 000, 180 000 000]

      //converting coordinates to 4 bytes by the euclidean division by 16777216 (to have a quotient below 255) and then storing its the E.D. of its rest by 65536 and so on.

      if (lat < 0) lat = 360000000-lat;
      data[0] = lat/16777216;
      data[1] = (lat%16777216)/65536;
      data[2] = ((lat%16777216)%65536)/256;
      data[3] = lat%256;

      if (lng < 0) lng = 360000000-lng;
      data[4] = lng/16777216;
      data[5] = (lng%16777216)/65536;
      data[6] = ((lng%16777216)%65536)/256;
      data[7] = lng%256;
      
      data[8] = gps.date.month();
      data[9] = gps.date.day();
      data[10] = gps.time.hour();
      data[11] = gps.time.minute();
      
      //store data in eeprom

      //long datetime = minute+100*(hour+100*(day+100*month));

      for (byte i = 0; i < n; i++)
        writeEEPROM(last_address+i, data[0]);
      writeEEPROM(0, (int)(last_address+n)/256);
      writeEEPROM(1, (last_address+n)%256);       //storing the euclidean division of last written address by 255 in the two first slots of the EEPROM

      written = true;
    }
  }

  if (written) digitalWrite(resetPin, HIGH);
}
