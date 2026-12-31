/*
  =====================================================================================
   SmartVest.ino -- main entry point
  =====================================================================================
  An ESP32-based smart safety vest: it watches temperature/humidity, air quality,
  combustible gas, flame and fall/tilt, drives an escalating buzzer+LED alarm and a
  cooling fan, and hosts its own Wi-Fi network with a full control dashboard at
  http://192.168.4.1 -- no router, no app, no internet connection needed.

  Required libraries (install via Arduino IDE -> Tools -> Manage Libraries):
    - ArduinoJson         (by Benoit Blanchon)        v7+
    - DHT sensor library  (by Adafruit)
    - Adafruit Unified Sensor (dependency of the two libraries above)
    - Adafruit MPU6050
  Board: any ESP32 dev board, using the standard "ESP32" boards package in Arduino IDE.

  See config.h for the full pin map and every adjustable constant, and the README for
  wiring + setup instructions.

  ملخص الملف: دا نقطة بداية البرنامج كله. setup() بتتنفذ مرة واحدة بس عند تشغيل/إعادة
  تشغيل الجهاز (بتجهز كل حاجة)، وloop() بتتكرر بسرعة جداً طول ما الجهاز شغال (بتحدّث
  كل شيء وتخلي السيرفر يرد على الويبسايت). كل ملف .h هنا مسؤول عن جزء مختلف من المشروع:
    config.h      -> كل الأرقام والثوابت (بينات، واي فاي، توقيتات، ثريشهولدز)
    storage.h     -> الحفظ والقراءة من الذاكرة الدائمة (LittleFS)
    sensors.h     -> قراءة كل السينسورز
    alarm.h       -> منطق الإنذار، الزرار، المروحة
    web_server.h  -> سيرفر HTTP وربط الويبسايت بالهاردوير
    web_pages.h   -> صفحة الداشبورد نفسها (HTML/CSS/JS)
  =====================================================================================
*/
#include <WiFi.h>          // مكتبة الواي فاي المدمجة في ESP32 (مطلوبة لتشغيل Access Point)
#include "config.h"         // كل الثوابت والأرقام (بينات، واي فاي، توقيتات)
#include "storage.h"        // الحفظ والقراءة من LittleFS (settings وemployees)
#include "sensors.h"        // قراءة كل السينسورز
#include "alarm.h"          // منطق الإنذار والزرار والمروحة
#include "web_server.h"     // سيرفر HTTP والـ API

// بتتنفذ مرة واحدة بس عند التشغيل -- بتجهز كل الأنظمة بالترتيب الصحيح قبل ما الجهاز يبدأ شغله
void setup() {
  Serial.begin(115200);   // فتح بورت السيريال عشان نقدر نشوف رسائل التشخيص (debug) في Serial Monitor
  delay(100);               // تأخير قصير (100 ملي ثانية) عشان بورت السيريال يستقر قبل الطباعة عليه
  Serial.println(F("\n=== Smart Vest booting ==="));   // طباعة رسالة بداية التشغيل (F() بتخزن النص في الفلاش بدل الـ RAM)

  initStorage();   // 1. تجهيز LittleFS وقراءة الإعدادات/الموظفين المحفوظين من قبل
  initSensors();   // 2. تجهيز كل البينات (input/output) وبدء تشغيل DHT11 والـ MPU6050
  initAlarmIO();   // 3. تهيئة حالة الزرار الأولية (عشان ما نعتبرش الإقلاع "ضغطة")

  // تشغيل الـ ESP32 كـ Access Point (شبكة واي فاي خاصة بيه) بالـ IP الثابت المحدد في config.h
  WiFi.mode(WIFI_AP);                               // ضبط وضع الواي فاي على Access Point (مش محطة عميل)
  WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);   // تحديد الـ IP والجيتواي والسابنت ماسك بتاعة الشبكة
  WiFi.softAP(AP_SSID, AP_PASSWORD);                 // بدء تشغيل الشبكة فعلياً بالاسم والباسورد المحددين
  Serial.print(F("Access Point \""));                 // طباعة بداية رسالة التأكيد
  Serial.print(AP_SSID);                               // طباعة اسم الشبكة
  Serial.print(F("\" is up. Dashboard: http://"));     // طباعة باقي الرسالة
  Serial.println(WiFi.softAPIP());                     // طباعة الـ IP الفعلي للداشبورد

  initWebServer();   // 4. تسجيل كل الـ routes وتشغيل سيرفر الويب فعلياً
  Serial.println(F("Web server ready."));   // طباعة رسالة تأكيد إن كل شيء جاهز
}

// بتتكرر بسرعة جداً وباستمرار طول ما الجهاز شغال -- كل استدعاء هنا لازم يكون سريع
// (non-blocking) عشان السيرفر يفضل يرد على طلبات الويبسايت من غير تهنيج (lag)
void loop() {
  server.handleClient();   // رد على أي طلب HTTP جديد من الويبسايت (لو موجود)
  updateSensors();          // تحديث كل قراءات السينسورز
  updateAlarm();            // تحديث منطق الإنذار/الزرار/المروحة بناءً على القراءات الجديدة
}
