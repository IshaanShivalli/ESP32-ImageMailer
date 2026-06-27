#include "esp_camera.h"
#include <WiFi.h>
#include <ESP_Mail_Client.h>

//==================== WIFI ====================
#define WIFI_SSID     "daf6net"
#define WIFI_PASSWORD "NOTYOURNET"

//==================== EMAIL ===================
#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT 465

#define AUTHOR_EMAIL    "AUTHOR_EMAIL"
#define AUTHOR_PASSWORD "GOOGLE_APP_PASSWORD"

#define RECIPIENT_EMAIL "RECEPIENT_EMAIL"

//============= AI THINKER CAMERA =============
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5

#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

SMTPSession smtp;

unsigned long lastCapture = 0;
const unsigned long interval = 30000;

//=============================================
void smtpCallback(SMTP_Status status)
{
    Serial.println(status.info());
}

//=============================================
void initCamera()
{
    camera_config_t config;

    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;

    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;

    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;

    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;

    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;

    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;

    if (psramFound())
    {
        config.frame_size = FRAMESIZE_SVGA;
        config.jpeg_quality = 10;
        config.fb_count = 2;
    }
    else
    {
        config.frame_size = FRAMESIZE_VGA;
        config.jpeg_quality = 12;
        config.fb_count = 1;
    }

    esp_err_t err = esp_camera_init(&config);

    if (err != ESP_OK)
    {
        Serial.printf(
            "Camera init failed: 0x%x\n",
            err);

        while (true);
    }

    Serial.println("Camera initialized");
}

//=============================================
void sendPhoto()
{
    Serial.println("Capturing photo...");

    camera_fb_t *fb = esp_camera_fb_get();

    if (!fb)
    {
        Serial.println("Capture failed");
        return;
    }

    ESP_Mail_Session session;

    session.server.host_name = SMTP_HOST;
    session.server.port = SMTP_PORT;

    session.login.email = AUTHOR_EMAIL;
    session.login.password = AUTHOR_PASSWORD;
    session.login.user_domain = "";

    SMTP_Message message;

    message.sender.name = "ESP32-CAM";
    message.sender.email = AUTHOR_EMAIL;

    message.subject = "ESP32-CAM Photo";

    message.addRecipient(
        "Receiver",
        RECIPIENT_EMAIL
    );

    String body =
        "Photo captured by ESP32-CAM.\r\n"
        "Image size: " +
        String(fb->len) +
        " bytes";

    message.text.content = body.c_str();

    SMTP_Attachment att;

    att.descr.filename = "photo.jpg";
    att.descr.mime = "image/jpeg";

    att.blob.data = fb->buf;
    att.blob.size = fb->len;

    message.addAttachment(att);

    smtp.callback(smtpCallback);

    if (!smtp.connect(&session))
    {
        Serial.println(
            smtp.errorReason());

        esp_camera_fb_return(fb);
        return;
    }

    Serial.println("Sending email...");

    if (!MailClient.sendMail(
            &smtp,
            &message))
    {
        Serial.println(
            smtp.errorReason());
    }

    smtp.closeSession();

    esp_camera_fb_return(fb);
}

//=============================================
void setup()
{
    Serial.begin(115200);

    WiFi.begin(
        WIFI_SSID,
        WIFI_PASSWORD);

    Serial.print("Connecting");

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi connected");

    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    configTime(0, 0,
           "pool.ntp.org",
           "time.nist.gov");

    Serial.print("Waiting for NTP time");

    time_t now = time(nullptr);

    while (now < 100000) {
        delay(500);
        Serial.print(".");
        now = time(nullptr);
    }

    Serial.println();
    Serial.println("Time synchronized");

    initCamera();

    sendPhoto();

    lastCapture = millis();
}

//=============================================
void loop()
{
    if (millis() - lastCapture >= interval)
    {
        lastCapture = millis();

        sendPhoto();
    }
}