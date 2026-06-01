#include "modTinyGPSpp.h"                                                              //Library used for extracting the GPS module information
#include <stdio.h>
#include <WiFiNINA.h>                                                                 
#include <ArduinoHttpClient.h>                                                        //Library used for http requests and responses
#include <ArduinoJson.h>                                                              //Library used for parsing the data into json format


char ssid[] = "10600B";                                                                 // SSID {CHANGE THE wifi name BEFORE EXECUTING THE PROGRAM}
char pass[] = "Starkov@999";                                                              // PASS {CHANGE THE password BEFORE EXECUTING THE PROGRAM}
DynamicJsonDocument doc(2048);                                                         // JSON Variable 
unsigned long currMillis, prevMillis;
unsigned long delaytime = 60000;
String strJsonBuffer;
String responseBucket;
TinyGPSPlus gps;                                                                      // Tinygps variable 
float GPSLatitude,GPSLongitude;

char serverAddress[] = "trackinggpsece508.herokuapp.com";                                    // Server address
int port = 80;                                                                               // Port Number
WiFiClient wifi;

void setup() {
  Serial.begin(9600); delay(500);
  Serial1.begin(9600); delay(500);
  // check for the WiFi module:
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    while (true);
  }

                                                                                               // attempting to connect to Wifi network:  
  Serial.println("Connecting to Wifi...");
  int status = WL_IDLE_STATUS;
  while (status != WL_CONNECTED) {    
    Serial.println("Attempting to connect to WiFi: ");
    status = WiFi.begin(ssid, pass);    
    delay(250);
  }
  prevMillis = millis();  //initial start time

}
void loop() {

  currMillis = millis();

  if (currMillis - prevMillis >= delaytime)                                                   //Display after delaytime
    { 
      prevMillis = currMillis;

      if(WiFi.status() == WL_CONNECTED){
        smartDelay(250);  
        GPSLatitude = String(gps.location.lat(),5).toFloat();
        Serial.println(GPSLatitude);
        GPSLongitude = String(gps.location.lng(),5).toFloat();
        Serial.println(GPSLongitude);
        if(GPSLatitude != 0 && GPSLongitude != 0){
          doc["location"][0] = String(gps.location.lat(),5);
          doc["location"][1] = String(gps.location.lng(),5);
          serializeJson(doc, strJsonBuffer);  
          Serial.println(strJsonBuffer);
          HttpPostRequest(strJsonBuffer);
          strJsonBuffer = "";
          responseBucket = HttpRequestAndResponse();
        }else{
            Serial.println("GPS Module have to lock the position");
          }
      }else{
         Serial.println("Wifi Disconnected");
         }
    }
}

void HttpPostRequest(String strJsonBuffer){                                 //This function makes an HTTP Post request to the server.
  HttpClient client = HttpClient(wifi, serverAddress, port);
  Serial.println("making POST request");
  String contentType = "application/json";
  String postData = strJsonBuffer ;
  client.post("/loc", contentType, strJsonBuffer);
  // read the status code and body of the response
  int statusCode = client.responseStatusCode();
  //String response = client.responseBody();
  Serial.print("Status code: ");
  Serial.println(statusCode);
  strJsonBuffer = "";
  //Serial.print("Response: ");
  //Serial.println(response);
  
}

String HttpRequestAndResponse(){                                            //This function makes an HTTP GET request          
  Serial.println("making GET request");
  HttpClient client1 = HttpClient(wifi, serverAddress, port);
  client1.get("http://trackinggpsece508.herokuapp.com/loc");
  // read the status code and body of the response
  int statusCode = client1.responseStatusCode();
  String response = client1.responseBody();
  Serial.print("Status code: ");
  Serial.println(statusCode);
  Serial.print("Response: ");
  Serial.println(response);
  return response;
  }

static void smartDelay(unsigned long ms)                                    //Delay Function
{
  unsigned long start = millis();
  do 
  {
    while (Serial1.available())
      gps.encode(Serial1.read());
  } while (millis() - start < ms);
}
