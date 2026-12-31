/*
  =====================================================================================
   sensors.h -- reads every sensor on the vest and keeps a fresh copy in RAM
  =====================================================================================
  Nothing in here blocks: the DHT11 is only actually queried every DHT_READ_INTERVAL_MS
  (it's too slow to read every loop), everything else is read on every call to
  updateSensors(). The rest of the firmware just reads the g* globals below.

  ملخص الملف: هنا بس بنقرا كل السينسورز (حرارة، رطوبة، غاز، لهب، ميلان، زرار) ونخزن
  آخر قراءة في متغيرات عامة (g* globals). باقي الكود (alarm.h, web_server.h) بيقرا من
  المتغيرات دي بس، مش بيلمس الهاردوير مباشرة. كل حاجة هنا non-blocking (مش بتوقف البرنامج)
  عشان الويب سيرفر يفضل شغال من غير تهنيج.
  =====================================================================================
*/
#pragma once                        // الملف يتضمّن مرة واحدة بس في الكومبايل
#include <Arduino.h>                 // أساسيات أردوينو
#include <Wire.h>                    // مكتبة بروتوكول I2C (مطلوبة لحساس MPU6050)
#include <DHT.h>                     // مكتبة حساس الحرارة/الرطوبة DHT11
#include <Adafruit_MPU6050.h>        // مكتبة حساس الميلان/السقوط MPU6050
#include <Adafruit_Sensor.h>         // مكتبة عامة للسينسورز (مطلوبة كـ dependency لمكتبة MPU6050)
#include "config.h"                  // أرقام البينات والثوابت
#include "storage.h"                 // عشان نقدر نقرا/نحفظ settings (الثريشهولدز وقيم المعايرة)

DHT dht(PIN_DHT11, DHT_TYPE);   // أوبجكت حساس الحرارة/الرطوبة -- متوصل على البين المحدد في config.h ونوعه DHT11
Adafruit_MPU6050 mpu;           // أوبجكت حساس الميلان/السقوط (الاكسلرومتر والجيروسكوب)
bool gMpuOk = false;             // true لو الـ MPU6050 اتوصل وبدأ بنجاح وقت الإقلاع

// ----------------------------- live readings -----------------------------
// دول المتغيرات العامة اللي فيها آخر قراءة لكل سينسور -- باقي الملفات بتقرا منهم بس
float gTemp = NAN;               // آخر درجة حرارة متقروية (NAN لو لسه مفيش قراءة صحيحة)
float gHumidity = NAN;           // آخر نسبة رطوبة متقروية
int   gMQ2Raw = 0;               // آخر قراءة خام من حساس الغاز/الدخان MQ-2 (0-4095)
int   gMQ135Raw = 0;             // آخر قراءة خام من حساس جودة الهواء MQ-135 (0-4095)
bool  gFlameDetected = false;    // true لو حساس اللهب حاسس بحريقة دلوقتي
float gPitchDeg = 0;             // زاوية الـ pitch الحالية (درجات) من المتر الحالي
float gRollDeg = 0;              // زاوية الـ roll الحالية (درجات)
float gTiltDeviationDeg = 0;     // قد إيه الوضع الحالي مختلف عن "الوضع الطبيعي" المعاير (بالدرجات)
bool  gTiltOverThreshold = false;// الميل تجاوز الثريشهولد دلوقتي (خام، لحظي، من غير فلترة زمنية)
bool  gFallDetected = false;     // السقوط/الميلان الخطر بعد الفلترة الزمنية -- دا اللي alarm.h بيقرا منه

bool  gButtonRaw = false;        // true طول ما الزرار مضغوط فيزيائياً

unsigned long _lastDhtRead = 0;  // آخر وقت (millis) قرينا فيه الـ DHT11
unsigned long _tiltOverSince = 0;// من إمتى الميل بدأ يتجاوز الثريشهولد (0 = معدي حالياً)

// بتتنادى مرة واحدة من setup() -- بتجهز كل البينات (input/output) وتبدأ تشغيل كل السينسورز
void initSensors() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);   // الزرار: pull-up داخلي، فهو LOW لما يتضغط (متوصل بالأرض)
  pinMode(PIN_FLAME, INPUT_PULLUP);    // حساس اللهب: ديجيتال إنبوت مع pull-up
  pinMode(PIN_BUZZER, OUTPUT);          // البازر: مخرج
  pinMode(PIN_LED, OUTPUT);             // الليد: مخرج
  pinMode(PIN_RELAY_FAN, OUTPUT);       // الريلاي: مخرج
  // نبدأ بكل المخرجات في وضع الأمان (مقفولة) على حسب البولاريتي بتاعة كل مودول
  digitalWrite(PIN_BUZZER, BUZZER_ACTIVE_HIGH ? LOW : HIGH);          // قفل البازر من البداية
  digitalWrite(PIN_LED, LED_ACTIVE_HIGH ? LOW : HIGH);                 // قفل الليد من البداية
  digitalWrite(PIN_RELAY_FAN, RELAY_ACTIVE_LOW ? HIGH : LOW); // المروحة تبدأ مقفولة (OFF)

  dht.begin();   // تشغيل حساس الحرارة/الرطوبة

  Wire.begin(PIN_SDA, PIN_SCL);   // بدء باس الـ I2C على البينات المحددة في config.h
  gMpuOk = mpu.begin();           // محاولة الاتصال بالـ MPU6050 -- بترجع true لو نجحت
  if (gMpuOk) {                    // لو المتر اتوصل بنجاح
    // ضبط حساسية المتر والجيروسكوب وفلتر التردد (قيم معقولة لحركة جسم الإنسان)
    mpu.setAccelerometerRange(MPU6050_RANGE_4_G);     // مدى قياس التسارع (±4G)
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);          // مدى قياس سرعة الدوران (±500 درجة/ثانية)
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);        // عرض نطاق فلتر تنقية القراءات (21Hz)
  }
}

// بتقرا بيانات المتر الخام من MPU6050 وتحسب منها زاوية الميل الحالية، وتقرر لو فيه سقوط/ميلان خطر
static void readTiltFromMpu() {
  if (!gMpuOk) return;   // المتر مش متوصل -- مفيش حاجة نعملها
  sensors_event_t a, g, temp;   // متغيرات مؤقتة هتستقبل فيها قراءات المتر (acceleration, gyro, temperature)
  mpu.getEvent(&a, &g, &temp);   // قراءة الاكسلرومتر والجيروسكوب والحرارة الداخلية بتاعة المتر

  float ax = a.acceleration.x, ay = a.acceleration.y, az = a.acceleration.z;   // استخراج قيم التسارع على المحاور الثلاثة
  // حساب زاويتي الـ pitch والـ roll من عجلة الجاذبية على المحاور الثلاثة (معادلات فيزياء قياسية)
  gPitchDeg = atan2(ay, sqrt(ax * ax + az * az)) * 180.0 / PI;   // حساب زاوية الـ pitch بالدرجات
  gRollDeg  = atan2(-ax, az) * 180.0 / PI;                        // حساب زاوية الـ roll بالدرجات

  // الانحراف عن "الوضع الطبيعي" المعاير (tiltOffsetPitch/Roll) = المسافة بين الوضع الحالي والمعاير
  float dPitch = gPitchDeg - settings.tiltOffsetPitch;   // الفرق بين الـ pitch الحالي والمعاير
  float dRoll  = gRollDeg  - settings.tiltOffsetRoll;    // الفرق بين الـ roll الحالي والمعاير
  gTiltDeviationDeg = sqrt(dPitch * dPitch + dRoll * dRoll);   // المسافة الإجمالية (نظرية فيثاغورس) بين الوضعين

  bool overNow = gTiltDeviationDeg >= settings.tiltThresholdDeg;   // هل الانحراف الحالي تجاوز الثريشهولد؟
  gTiltOverThreshold = overNow;   // تسجيل الحالة اللحظية (من غير فلترة زمنية)

  // لازم الميل يفضل متجاوز الثريشهولد لمدة TILT_TRIGGER_HOLD_MS قبل ما نعتبره سقوط حقيقي --
  // ده بيمنع إنذار كاذب من حركة عادية سريعة (زي الانحناء لحظة واحدة).
  if (overNow) {   // لو متجاوز الثريشهولد دلوقتي
    if (_tiltOverSince == 0) _tiltOverSince = millis();   // أول لحظة بدأ يتجاوز -- نسجل الوقت
    gFallDetected = (millis() - _tiltOverSince) >= TILT_TRIGGER_HOLD_MS;   // سقوط حقيقي لو عدى الوقت المطلوب
  } else {   // لو مش متجاوز الثريشهولد
    _tiltOverSince = 0;      // نصفّر العداد (مفيش تجاوز مستمر)
    gFallDetected = false;   // مفيش سقوط
  }
}

// بتتنادى لما تضغط "Calibrate Now" من الويبسايت -- بتخلي الوضع الحالي هو "الوضع الطبيعي" الجديد
void calibrateTiltNow() {
  // أي وضعية الفيست فيها دلوقتي بقت هي الوضعية "الطبيعية" الجديدة.
  settings.tiltOffsetPitch = gPitchDeg;   // حفظ قيمة الـ pitch الحالية كخط أساس جديد
  settings.tiltOffsetRoll  = gRollDeg;    // حفظ قيمة الـ roll الحالية كخط أساس جديد
  saveSettings();        // بتحفظ القيمتين فوراً على الفلاش (LittleFS) عشان تفضل محفوظة بعد إعادة التشغيل
  _tiltOverSince = 0;    // نصفّر عداد المدة عشان ما نعتبرش إنه لسه متجاوز من قبل المعايرة
  gFallDetected = false; // نلغي أي حالة سقوط كانت مسجلة قبل المعايرة
}

// بتتنادى كل loop() -- بتحدّث كل قراءات السينسورز (دي الدالة الوحيدة اللي باقي الكود محتاج يناديها)
void updateSensors() {
  unsigned long now = millis();   // الوقت الحالي (ملي ثانية من بداية تشغيل الجهاز)

  // الـ DHT11 بطيء، فبنقراه بس كل DHT_READ_INTERVAL_MS (مش كل مرة تمر على اللوب) عشان ما يعطلش الباقي
  if (now - _lastDhtRead >= DHT_READ_INTERVAL_MS) {   // عدى وقت القراءة المسموح؟
    _lastDhtRead = now;              // تسجيل وقت هذه القراءة
    float t = dht.readTemperature();   // قراءة درجة الحرارة من الحساس
    float h = dht.readHumidity();      // قراءة نسبة الرطوبة من الحساس
    if (!isnan(t)) gTemp = t;       // لو القراءة فشلت (NAN) نسيب القيمة القديمة زي ما هي
    if (!isnan(h)) gHumidity = h;   // نفس الشيء بالنسبة للرطوبة
  }

  gMQ2Raw   = analogRead(PIN_MQ2);     // قراءة أنالوج مباشرة (سريعة، نقدر نعملها كل مرة)
  gMQ135Raw = analogRead(PIN_MQ135);   // قراءة أنالوج مباشرة لحساس جودة الهواء

  bool flamePin = digitalRead(PIN_FLAME);   // قراءة الحالة الديجيتال لحساس اللهب
  gFlameDetected = FLAME_ACTIVE_LOW ? (flamePin == LOW) : (flamePin == HIGH);   // تفسير القراءة حسب بولاريتي المودول

  gButtonRaw = (digitalRead(PIN_BUTTON) == LOW);   // الزرار متوصل بـ pull-up، فهو LOW لما يتضغط

  readTiltFromMpu();   // تحديث قراءات الميلان/السقوط
}
