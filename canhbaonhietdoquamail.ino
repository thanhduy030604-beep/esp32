#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP_Mail_Client.h>

// WiFi
const char* ssid = "U05L21.ĐN";
const char* password = "Trung250576";

// Email cấu hình
#define EMAIL_SENDER     "taimoi12122004@gmail.com"
#define EMAIL_PASS       "fdwg ujhf fjen bgrw"
#define SMTP_SERVER      "smtp.gmail.com"
#define SMTP_PORT        465
#define EMAIL_SUBJECT    "[ALERT] ESP32 Temperature"

// Email nhận mặc định
String emailNhan = "duongduyen5787@gmail.com";
String emailEnable = "true";
String emailChecked = "checked";
String nguongNhiet = "25.0";
String nhietDoStr;
bool daGui = false;

// Webserver
AsyncWebServer server(80);

// DS18B20
const int chanDS18B20 = 4;
OneWire oneWire(chanDS18B20);
DallasTemperature camBien(&oneWire);

// Chân đèn cảnh báo
const int ledPin = 5;   // GPIO D5
String ledStatus = "Tắt"; // hiển thị trên web

// SMTP
SMTPSession smtp;

// Giao diện web
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Email Cảnh báo Nhiệt độ</title>
</head>
<body>
  <h2>Nhiệt độ: %TEMP% °C</h2>
  <h3>Trạng thái đèn: %LED%</h3>
  <form action="/get">
    Email: <input type="email" name="email" value="%EMAIL%" required><br>
    Bật Email <input type="checkbox" name="enable" value="true" %CHECKED%><br>
    Ngưỡng °C <input type="number" step="0.1" name="threshold" value="%THRESH%" required><br>
    <input type="submit" value="Lưu">
  </form>
</body>
</html>)rawliteral";

// Hàm thay dữ liệu vào HTML
String htmlProcessor(const String& var){
  if(var == "TEMP") return nhietDoStr;
  if(var == "EMAIL") return emailNhan;
  if(var == "CHECKED") return emailChecked;
  if(var == "THRESH") return nguongNhiet;
  if(var == "LED") return ledStatus;
  return String();
}

// Gửi Email
bool guiEmail(String noiDung) {
  ESP_Mail_Session session;
  session.server.host_name = SMTP_SERVER;
  session.server.port = SMTP_PORT;
  session.login.email = EMAIL_SENDER;
  session.login.password = EMAIL_PASS;

  SMTP_Message message;
  message.sender.name = "ESP32";
  message.sender.email = EMAIL_SENDER;
  message.subject = EMAIL_SUBJECT;
  message.addRecipient("User", emailNhan);
  message.text.content = noiDung.c_str();
  
  if (!smtp.connect(&session)) return false;
  if (!MailClient.sendMail(&smtp, &message)) return false;
  smtp.closeSession();
  return true;
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  if (WiFi.waitForConnectResult() != WL_CONNECTED) return;
  Serial.print("ESP IP: "); Serial.println(WiFi.localIP());

  camBien.begin();

  pinMode(ledPin, OUTPUT);  // Cấu hình chân D5 làm output
  digitalWrite(ledPin, LOW); // Ban đầu tắt đèn

  // Trang chính
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req){
    req->send(200, "text/html", index_html, htmlProcessor);
  });

  // Nhận dữ liệu
  server.on("/get", HTTP_GET, [](AsyncWebServerRequest *req){
    if (req->hasParam("email")) emailNhan = req->getParam("email")->value();
    if (req->hasParam("enable")) { emailEnable = "true"; emailChecked = "checked"; }
    else { emailEnable = "false"; emailChecked = ""; }
    if (req->hasParam("threshold")) nguongNhiet = req->getParam("threshold")->value();
    req->send(200, "text/html", "Đã lưu! <a href='/'>Quay lại</a>");
  });

  server.begin();
  MailClient.networkReconnect(true);
}

void loop() {
  static unsigned long t = 0;
  if (millis() - t >= 5000) {
    t = millis();
    camBien.requestTemperatures();
    float nhietDo = camBien.getTempCByIndex(0);
    nhietDoStr = String(nhietDo, 2);  // hiển thị 2 chữ số sau dấu thập phân
    Serial.println("Nhiệt độ: " + nhietDoStr);

    float nguong = nguongNhiet.toFloat();

    // Kiểm tra và bật/tắt đèn cảnh báo
    if (nhietDo > nguong) {
      digitalWrite(ledPin, HIGH);  
      ledStatus = "Bật";
    } else {
      digitalWrite(ledPin, LOW);   
      ledStatus = "Tắt";
    }

    // Gửi email
    if (emailEnable == "true") {
      if (nhietDo > nguong && !daGui) {
        if (guiEmail("Cảnh báo: Nhiệt độ vượt ngưỡng! Hiện tại: " + nhietDoStr + " °C")) daGui = true;
      } 
      else if (nhietDo < nguong && daGui) {
        if (guiEmail("Thông báo: Nhiệt độ đã về dưới ngưỡng. Hiện tại: " + nhietDoStr + " °C")) daGui = false;
      }
    }
  }
}
