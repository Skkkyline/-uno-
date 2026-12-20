#include <Servo.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// WiFi and MQTT server credentials
const char *ssid = "Im Chenghans daddy";
const char *password = "20041025";
const char *mqtt_server = "192.168.51.211";

WiFiClient espClient;
PubSubClient client(espClient);

Servo myServo;
const int TrigPin = 13;
const int EchoPin = 12;
const int leftTrack = 15;  // 修改为 ESP8266 相应的引脚
const int rightTrack = A0; // 修改为 ESP8266 相应的引脚

enum Mode { AUTO_OBSTACLE, AUTO_TRACKING, MANUAL};
Mode currentMode = AUTO_OBSTACLE; // 默认模式为自动避障

bool autoMode = true; // 自动模式标志

void carInit()
{
  //左轮信号初始化
  pinMode(2,OUTPUT);
  pinMode(0,OUTPUT);
  //右轮信号初始化
  pinMode(4,OUTPUT);
  pinMode(5,OUTPUT);
}

void Stop()
{
  //小车停
  digitalWrite(2,LOW);
  digitalWrite(0,LOW);
  digitalWrite(4,LOW);
  digitalWrite(5,LOW);
}

void Proceed()
{
      //小车前进
  analogWrite(2,0);//R
  analogWrite(0,60);//R
  analogWrite(4,0);
  analogWrite(5,60);
}

void Retreat()
{
  //小车后退
  digitalWrite(2,HIGH);
  digitalWrite(0,LOW);
  digitalWrite(4,LOW);
  digitalWrite(5,HIGH);
}

void Leftturn()
{
    //小车左转(右轮前，左轮后)
  digitalWrite(2,LOW); 
  analogWrite(0,80);
  digitalWrite(4,LOW);
  analogWrite(5,250);
  
}

void Rightturn()
{
    //小车右转(左轮前，右轮后)
  digitalWrite(2,LOW);
  analogWrite(0,250);
  digitalWrite(4,LOW);
  analogWrite(5,80);
}

long getDistance() {
  long distance;
  long EchoTime;
  digitalWrite(TrigPin, LOW);     
  delayMicroseconds(2);
  digitalWrite(TrigPin, HIGH); 
  delayMicroseconds(10);
  digitalWrite(TrigPin, LOW); 
  EchoTime = pulseIn(EchoPin, HIGH);   
  distance = EchoTime * 0.017;
  return distance; 
}

void setupWiFi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("ESP8266Client")) {
      Serial.println("connected");
      client.subscribe("car/control");
      client.subscribe("car/mode");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  payload[length] = '\0'; // 将payload处理为字符串
  String message = String((char*)payload);
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  Serial.println(message);

  if (String(topic) == "car/mode") {
    if (message == "auto_obstacle") {
      currentMode = AUTO_OBSTACLE;
    } else if (message == "auto_tracking") {
      currentMode = AUTO_TRACKING;
    } else if (message == "manual") {
      currentMode = MANUAL;
    }
  } else if (String(topic) == "car/control") {
    if (currentMode == MANUAL) {
      if (message == "proceed") {
        Proceed();
      } else if (message == "retreat") {
        Retreat();
      } else if (message == "left") {
        Leftturn();
      } else if (message == "right") {
        Rightturn();
      } else if (message == "stop") {
        Stop();
      }
    }
  }
}

void setup() {
  Serial.begin(9600);
  carInit();
  pinMode(TrigPin, OUTPUT);
  pinMode(EchoPin, INPUT);
  pinMode(leftTrack, INPUT);
  pinMode(rightTrack, INPUT);

  myServo.attach(14);

  setupWiFi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  if (currentMode == AUTO_OBSTACLE) {
    long middleDistance;
    myServo.write(100); // 正前方
    delay(500);
    middleDistance = getDistance();
    Serial.print("中间距离是：");
    Serial.println(middleDistance);

    if (middleDistance < 35) {
      Stop();
      myServo.write(30); // 右方向
      delay(500);
      long rightDistance = getDistance();
      Serial.print("右边距离是：");
      Serial.println(rightDistance);

      myServo.write(100); // 正前方
      delay(500);

      myServo.write(170); // 左方向
      delay(500);
      long leftDistance = getDistance();
      Serial.print("左边距离是：");
      Serial.println(leftDistance);

      myServo.write(100); // 回到正前方
      delay(500);

      if (leftDistance > rightDistance) {
        Serial.println("左转");
        Leftturn();
        delay(100);
        Stop();
      } else if (leftDistance < rightDistance) {
        Serial.println("右转");
        Rightturn();
        delay(100);
        Stop();
      }
    } else {
      Proceed();
    }
  } else if (currentMode == AUTO_TRACKING) {
    if (digitalRead(leftTrack) == 1 && digitalRead(rightTrack) == 0) {
      Leftturn();
    } else if (digitalRead(leftTrack) == 0 && digitalRead(rightTrack) == 1) {
      Rightturn();
    } else if (digitalRead(leftTrack) == 0 && digitalRead(rightTrack) == 0) {
      Proceed();
    } else {
      Stop();
    }
  }
}
