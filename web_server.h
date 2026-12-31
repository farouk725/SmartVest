/*
  =====================================================================================
   web_server.h -- the HTTP server: serves the dashboard and its JSON API
  =====================================================================================
  Routes:
    GET  /                    -> the dashboard page (web_pages.h)
    GET  /api/status          -> live sensor + alarm + component state (polled every 1s)
    POST /api/control         -> { "action": "..." } runs one control action
    GET  /api/settings        -> current adjustable thresholds
    POST /api/settings        -> saves new thresholds
    GET  /api/employees       -> the employee list
    POST /api/employees       -> add a new employee
    PUT  /api/employees?id=N  -> edit an employee
    DELETE /api/employees?id=N-> remove an employee
    GET  /api/employee?id=N   -> one employee + its vest's live readings (if it matches
                                  the one vest currently connected)

  ملخص الملف: دا الجسر بين الهاردوير (sensors.h, alarm.h, storage.h) والويبسايت
  (web_pages.h). بيشغل سيرفر HTTP على البورت 80، وبيعرّف كل الـ routes (الروابط) اللي
  الويبسايت بتتكلم معاها عن طريق JSON. أي زرار تدوس عليه في الموقع، في النهاية بيبعت
  طلب لواحد من الـ routes دي.
  =====================================================================================
*/
#pragma once                   // الملف يتضمّن مرة واحدة بس
#include <WebServer.h>          // مكتبة سيرفر HTTP المدمجة في ESP32
#include <ArduinoJson.h>        // قراءة/كتابة JSON
#include "config.h"             // الثوابت
#include "storage.h"            // settings وemployees
#include "sensors.h"            // قراءات السينسورز الحية
#include "alarm.h"              // منطق الإنذار والتحكم في المكونات
#include "web_pages.h"          // صفحة الداشبورد (INDEX_HTML)

WebServer server(WEB_PORT);   // أوبجكت السيرفر نفسه، شغال على البورت 80

// ----------------------------- small helpers -----------------------------

// بتحول أي JsonDocument لنص وتبعته كرد HTTP بنوع application/json
static void sendJson(JsonDocument &doc) {
  String out;                      // نص هنخزن فيه الـ JSON النهائي
  serializeJson(doc, out);          // تحويل المستند لنص JSON
  server.send(200, "application/json", out);   // إرسال الرد بكود 200 (نجاح) ونوع JSON
}

// رد سريع وموحّد لحالة {ok: true/false} مع رسالة اختيارية -- مستخدمة في أغلب أوامر التحكم
static void sendOk(bool ok, const char *message = nullptr) {
  JsonDocument doc;         // مستند JSON فاضي
  doc["ok"] = ok;            // تسجيل حالة النجاح/الفشل
  if (message) doc["message"] = message;   // إضافة رسالة توضيحية لو موجودة
  sendJson(doc);             // إرسال الرد
}

// بتحول enum وضع المروحة لنص مفهوم يتبعت للويبسايت
static const char* fanModeToStr(FanMode m) {
  switch (m) {   // فحص قيمة enum الحالية
    case FAN_MANUAL_ON:  return "MANUAL_ON";    // تشغيل إجباري
    case FAN_MANUAL_OFF: return "MANUAL_OFF";   // إيقاف إجباري
    default:             return "AUTO";          // أوتوماتيك (الحالة الافتراضية)
  }
}

// لو البت (bit) الخاص بسبب معين موجود في الـ mask، بتضيف كود السبب (نص) لمصفوفة الأسباب
static void appendReasonCode(JsonArray &arr, uint8_t mask, uint8_t bit, const char *code) {
  if (mask & bit) arr.add(code);   // فحص البت وإضافة الكود النصي للمصفوفة لو موجود
}

// ----------------------------- route handlers -----------------------------

// GET / -- بترجع صفحة الداشبورد كاملة (الـ HTML/CSS/JS المخزنين في web_pages.h) مباشرة من الفلاش
static void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);   // إرسال صفحة الـ HTML من PROGMEM (الفلاش) مباشرة
}

// GET /api/status -- بترجع كل حالة النظام الحالية دفعة واحدة: قراءات السينسورز، حالة
// الإنذار، حالة المكونات (ليد/بازر/مروحة). الويبسايت بتنادي على الرابط دا كل ثانية.
static void handleStatus() {
  JsonDocument doc;   // مستند JSON فاضي هنبني فيه كل الرد
  // لو القراءة لسه مفيش (NAN)، نبعت null بدل رقم غلط
  if (isnan(gTemp)) doc["temp"] = nullptr; else doc["temp"] = (double)gTemp;           // درجة الحرارة أو null
  if (isnan(gHumidity)) doc["humidity"] = nullptr; else doc["humidity"] = (double)gHumidity;   // الرطوبة أو null
  doc["mq2"]       = gMQ2Raw;            // قراءة الغاز/الدخان الخام
  doc["mq135"]     = gMQ135Raw;          // قراءة جودة الهواء الخام
  doc["flame"]     = gFlameDetected;     // في حريقة ولا لأ
  doc["tiltDeviation"] = gTiltDeviationDeg;   // مقدار الانحراف عن الوضع الطبيعي
  doc["fallDetected"]  = gFallDetected;        // في سقوط/ميلان خطر ولا لأ
  doc["buttonPressed"] = gButtonRaw;           // الزرار مضغوط دلوقتي ولا لأ

  doc["fanMode"]    = fanModeToStr(gFanMode);   // وضع المروحة كنص
  doc["fanRunning"] = gFanRunning;               // المروحة شغالة فعلياً ولا لأ
  doc["ledOn"]      = gOutputLedOn;              // الليد شغالة ولا لأ
  doc["buzzerOn"]   = gOutputBuzzerOn;           // البازر شغال ولا لأ

  doc["alarmActive"]    = gAlarmActive;     // الإنذار شغال ولا لأ
  doc["alarmSnoozed"]   = gAlarmSnoozed;    // الإنذار متأجل ولا لأ
  doc["alarmStage"]     = currentAlarmStage();   // أنهي مرحلة (1/2/3) أو 0
  doc["alarmStartedAt"] = gAlarmStartedAt; // معرّف ثابت لإنذار معين -- بيساعد الفرونت إند يعرف "هو ده نفس الإنذار اللي قفلته ولا إنذار جديد"

  JsonArray reasons = doc["alarmReasons"].to<JsonArray>();   // إنشاء مصفوفة فاضية للأسباب
  uint8_t r = currentAlarmReasons();   // جمع كل الأسباب الشغالة دلوقتي كـ bitmask
  appendReasonCode(reasons, r, REASON_FALL,   "FALL");     // إضافة سبب السقوط لو موجود
  appendReasonCode(reasons, r, REASON_TEMP,   "TEMP");     // إضافة سبب الحرارة لو موجود
  appendReasonCode(reasons, r, REASON_MQ2,    "MQ2");      // إضافة سبب الغاز لو موجود
  appendReasonCode(reasons, r, REASON_MQ135,  "MQ135");    // إضافة سبب جودة الهواء لو موجود
  appendReasonCode(reasons, r, REASON_FLAME,  "FLAME");    // إضافة سبب الحريقة لو موجود
  appendReasonCode(reasons, r, REASON_MANUAL, "MANUAL");   // إضافة سبب الضغط اليدوي لو موجود
  appendReasonCode(reasons, r, REASON_TEST,   "TEST");     // إضافة سبب التجربة لو موجود

  doc["uptime"] = millis();        // مدة تشغيل الجهاز بالملي ثانية من آخر تشغيل
  doc["ssid"] = AP_SSID;            // اسم شبكة الواي فاي (للعرض في تاب المعلومات)
  doc["ip"]   = "192.168.4.1";      // الـ IP الثابت بتاع الداشبورد

  sendJson(doc);   // إرسال كل البيانات دفعة واحدة كرد JSON
}

// POST /api/control -- بتستقبل {"action": "..."} وتنفّذ أمر واحد من مجموعة أوامر التحكم
// (تشغيل/تقفيل ليد، تجربة بازر، وضع المروحة، إيقاف/تجربة/تهدية الإنذار، معايرة الميلان)
static void handleControl() {
  JsonDocument body;   // مستند JSON هنحمّل فيه الطلب المستقبل
  DeserializationError err = deserializeJson(body, server.arg("plain"));   // قراءة وتحليل الطلب كـ JSON
  if (err) { sendOk(false, "Bad request body"); return; }   // فشل التحليل -- نرد بخطأ ونوقف

  String action = body["action"] | "";   // استخراج اسم الأمر المطلوب (فاضي لو غير موجود)

  if (action == "led_on") {
    sendOk(manualSetLed(true), "LED is controlled by the alarm right now");   // تشغيل الليد يدوي
  } else if (action == "led_off") {
    sendOk(manualSetLed(false), "LED is controlled by the alarm right now");   // تقفيل الليد يدوي
  } else if (action == "buzzer_test") {
    sendOk(manualBuzzerTest(), "Buzzer is controlled by the alarm right now");   // بييب تجربة للبازر
  } else if (action == "fan_auto") {
    gFanMode = FAN_AUTO; sendOk(true);   // تحويل المروحة لوضع أوتوماتيك
  } else if (action == "fan_on") {
    gFanMode = FAN_MANUAL_ON; sendOk(true);   // تشغيل المروحة إجباري
  } else if (action == "fan_off") {
    gFanMode = FAN_MANUAL_OFF; sendOk(true);   // تقفيل المروحة إجباري
  } else if (action == "snooze") {
    snoozeAlarm(); sendOk(true);   // تأجيل الإنذار دقيقة
  } else if (action == "stop_alarm") {
    adminStopAlarm(); sendOk(true);   // توقيف الإنذار بالكامل
  } else if (action == "test_alarm") {
    triggerTestAlarm(); sendOk(true);   // تشغيل إنذار تجريبي
  } else if (action == "calibrate_tilt") {
    calibrateTiltNow(); sendOk(true);   // معايرة الميلان على الوضع الحالي
  } else {
    sendOk(false, "Unknown action");   // أمر غير معروف -- رد بخطأ
  }
}

// بترجع الإعدادات الحالية (الثريشهولدز) كـ JSON -- مستخدمة في GET و بعد الحفظ في POST
static void sendSettingsJson() {
  JsonDocument doc;   // مستند JSON فاضي
  doc["tempAlarmC"]       = settings.tempAlarmC;        // درجة حرارة الإنذار
  doc["fanAutoTempC"]     = settings.fanAutoTempC;      // درجة حرارة تشغيل المروحة
  doc["mq2Threshold"]     = settings.mq2Threshold;      // ثريشهولد الغاز
  doc["mq135Threshold"]   = settings.mq135Threshold;    // ثريشهولد جودة الهواء
  doc["tiltThresholdDeg"] = settings.tiltThresholdDeg;  // ثريشهولد الميلان
  sendJson(doc);   // إرسال الرد
}

// GET /api/settings -- بتبعت الإعدادات الحالية للويبسايت (تاب Settings بيحمّلها عند الفتح)
static void handleGetSettings() { sendSettingsJson(); }

// POST /api/settings -- بتستقبل إعدادات جديدة من تاب Settings وتحفظها
static void handlePostSettings() {
  JsonDocument body;   // مستند JSON هنحمّل فيه الطلب المستقبل
  DeserializationError err = deserializeJson(body, server.arg("plain"));   // قراءة وتحليل الطلب
  if (err) { sendOk(false, "Bad request body"); return; }   // فشل التحليل -- رد بخطأ ونوقف

  // بنستخدم isNull()+as<>() بدل is<float>()/is<int>() لأن رقم صحيح زي 45 لما الجافاسكريبت
  // تعمله JSON.stringify() بيتبعت كـ "45" من غير فاصلة عشرية، وArduinoJson بيقراه integer --
  // is<float>() كانت هترفضه غلط.
  if (!body["tempAlarmC"].isNull())       settings.tempAlarmC       = body["tempAlarmC"].as<float>();   // تحديث درجة حرارة الإنذار لو اتبعتت
  if (!body["fanAutoTempC"].isNull())     settings.fanAutoTempC     = body["fanAutoTempC"].as<float>();   // تحديث درجة حرارة المروحة لو اتبعتت
  if (!body["mq2Threshold"].isNull())     settings.mq2Threshold     = body["mq2Threshold"].as<int>();     // تحديث ثريشهولد الغاز لو اتبعت
  if (!body["mq135Threshold"].isNull())   settings.mq135Threshold   = body["mq135Threshold"].as<int>();   // تحديث ثريشهولد جودة الهواء لو اتبعت
  if (!body["tiltThresholdDeg"].isNull()) settings.tiltThresholdDeg = body["tiltThresholdDeg"].as<float>();   // تحديث ثريشهولد الميلان لو اتبعت

  saveSettings();        // حفظ فوري على الفلاش عشان يفضل محفوظ بعد إعادة التشغيل
  sendSettingsJson();     // رجّع الإعدادات المحدّثة كتأكيد
}

// بتحول بيانات موظف واحد لـ JsonDocument -- مستخدمة في رد إضافة/تعديل موظف
static JsonDocument employeeToDoc(const Employee &e) {
  JsonDocument doc;      // مستند JSON فاضي
  doc["id"]       = e.id;         // الـ ID
  doc["name"]     = e.name;       // الاسم
  doc["position"] = e.position;   // الوظيفة
  doc["vestId"]   = e.vestId;     // كود الفيست
  return doc;   // رجوع المستند الجاهز
}

// GET /api/employees -- بترجع قايمة كل الموظفين (مستخدمة لبناء شبكة الكروت في تاب Employees)
static void handleGetEmployees() {
  JsonDocument doc;   // مستند JSON فاضي
  JsonArray arr = doc["employees"].to<JsonArray>();   // إنشاء مصفوفة فاضية للموظفين
  for (auto &e : employees) {   // المرور على كل موظف في قايمة الـ RAM
    JsonObject o = arr.add<JsonObject>();   // إضافة عنصر جديد في المصفوفة
    o["id"] = e.id; o["name"] = e.name; o["position"] = e.position; o["vestId"] = e.vestId;   // تعبية بياناته
  }
  sendJson(doc);   // إرسال القايمة كاملة
}

// POST /api/employees -- بتضيف موظف جديد بالبيانات المبعوتة من فورم "Add Employee"
static void handlePostEmployee() {
  JsonDocument body;   // مستند JSON هنحمّل فيه الطلب
  DeserializationError err = deserializeJson(body, server.arg("plain"));   // قراءة وتحليل الطلب
  if (err) { sendOk(false, "Bad request body"); return; }   // فشل التحليل -- رد بخطأ

  Employee e;   // إنشاء موظف جديد فاضي
  e.id = nextEmployeeId++;   // ID جديد تلقائي (وزيادة العداد للمرة الجاية)
  e.name     = String((const char*)(body["name"] | ""));             // استخراج الاسم من الطلب
  e.position = String((const char*)(body["position"] | ""));         // استخراج الوظيفة من الطلب
  e.vestId   = String((const char*)(body["vestId"] | DEFAULT_VEST_ID));   // استخراج كود الفيست (أو الافتراضي)
  employees.push_back(e);   // إضافة الموظف لقايمة الـ RAM
  saveEmployees();   // حفظ فوري على الفلاش

  JsonDocument doc = employeeToDoc(e);   // تحويل بيانات الموظف الجديد لـ JSON
  sendJson(doc);   // إرسال بيانات الموظف الجديد كتأكيد
}

// PUT /api/employees?id=N -- بتعدّل بيانات موظف موجود (الاسم/الوظيفة/الفيست آي دي)
static void handlePutEmployee() {
  if (!server.hasArg("id")) { sendOk(false, "Missing id"); return; }   // لازم يكون في id في الرابط
  int id = server.arg("id").toInt();   // تحويل الـ id من نص لرقم
  Employee *e = findEmployeeById(id);   // البحث عن الموظف بالـ id
  if (!e) { sendOk(false, "Employee not found"); return; }   // الموظف غير موجود -- رد بخطأ

  JsonDocument body;   // مستند JSON للطلب
  DeserializationError err = deserializeJson(body, server.arg("plain"));   // قراءة وتحليل الطلب
  if (err) { sendOk(false, "Bad request body"); return; }   // فشل التحليل -- رد بخطأ

  // نعدّل بس الحقول اللي اتبعتت فعلاً، ونسيب الباقي زي ما هو
  if (!body["name"].isNull())     e->name     = String((const char*)body["name"]);       // تحديث الاسم لو اتبعت
  if (!body["position"].isNull()) e->position = String((const char*)body["position"]);   // تحديث الوظيفة لو اتبعتت
  if (!body["vestId"].isNull())   e->vestId   = String((const char*)body["vestId"]);     // تحديث كود الفيست لو اتبعت
  saveEmployees();   // حفظ التعديلات فوراً

  JsonDocument doc = employeeToDoc(*e);   // تحويل البيانات المحدّثة لـ JSON
  sendJson(doc);   // إرسال البيانات المحدّثة كتأكيد
}

// DELETE /api/employees?id=N -- بتحذف موظف بالـ ID
static void handleDeleteEmployee() {
  if (!server.hasArg("id")) { sendOk(false, "Missing id"); return; }   // لازم يكون في id في الرابط
  int id = server.arg("id").toInt();   // تحويل الـ id لرقم
  sendOk(deleteEmployeeById(id));   // حذف الموظف والرد بنتيجة العملية
}

// GET /api/employee?id=N -- بترجع بيانات موظف واحد + قراءات الفيست الخاصة بيه لو كان فيستو
// هو الفيست الفيزيائي المتوصل دلوقتي (بتفتح لما تدوس على كارت موظف في تاب Employees)
static void handleGetEmployee() {
  if (!server.hasArg("id")) { sendOk(false, "Missing id"); return; }   // لازم يكون في id في الرابط
  int id = server.arg("id").toInt();   // تحويل الـ id لرقم
  Employee *e = findEmployeeById(id);   // البحث عن الموظف
  if (!e) { sendOk(false, "Employee not found"); return; }   // غير موجود -- رد بخطأ

  JsonDocument doc;   // مستند JSON للرد
  JsonObject eo = doc["employee"].to<JsonObject>();   // إنشاء object فرعي لبيانات الموظف
  eo["id"] = e->id; eo["name"] = e->name; eo["position"] = e->position; eo["vestId"] = e->vestId;   // تعبية بياناته

  // مفيش غير فيست فيزيائي واحد دلوقتي (DEFAULT_VEST_ID) -- أي موظف متحدد له فيست تاني
  // مش هيكون ليه قراءات لحد ما يتوصل فيست فعلي بالـ ID دا بعدين.
  if (e->vestId == DEFAULT_VEST_ID) {   // الموظف متحدد له الفيست الفيزيائي المتصل دلوقتي
    JsonObject live = doc["live"].to<JsonObject>();   // إنشاء object فرعي للقراءات الحية
    if (isnan(gTemp)) live["temp"] = nullptr; else live["temp"] = (double)gTemp;   // الحرارة أو null
    if (isnan(gHumidity)) live["humidity"] = nullptr; else live["humidity"] = (double)gHumidity;   // الرطوبة أو null
    live["mq2"]   = gMQ2Raw;              // قراءة الغاز الخام
    live["mq135"] = gMQ135Raw;            // قراءة جودة الهواء الخام
    live["flame"] = gFlameDetected;       // في حريقة ولا لأ
    live["tiltDeviation"] = gTiltDeviationDeg;   // مقدار الانحراف عن الوضع الطبيعي
    live["fallDetected"]  = gFallDetected;        // في سقوط ولا لأ
  } else {
    doc["live"] = nullptr;   // الموظف على فيست تاني غير متصل دلوقتي -- مفيش قراءات حية
  }

  sendJson(doc);   // إرسال الرد الكامل
}

// أي رابط غير معروف -- رد 404 عادي
static void handleNotFound() {
  server.send(404, "text/plain", "Not found");   // إرسال رد 404 بسيط
}

// بتتنادى مرة واحدة من setup() -- بتسجل كل الـ routes (الروابط) وتبدأ تشغيل السيرفر فعلياً
void initWebServer() {
  server.on("/", HTTP_GET, handleRoot);                              // ربط GET / بصفحة الداشبورد
  server.on("/api/status", HTTP_GET, handleStatus);                   // ربط GET /api/status بدالة الحالة
  server.on("/api/control", HTTP_POST, handleControl);                 // ربط POST /api/control بدالة التحكم
  server.on("/api/settings", HTTP_GET, handleGetSettings);             // ربط GET /api/settings بدالة قراءة الإعدادات
  server.on("/api/settings", HTTP_POST, handlePostSettings);           // ربط POST /api/settings بدالة حفظ الإعدادات
  server.on("/api/employees", HTTP_GET, handleGetEmployees);           // ربط GET /api/employees بدالة قراءة القايمة
  server.on("/api/employees", HTTP_POST, handlePostEmployee);          // ربط POST /api/employees بدالة الإضافة
  server.on("/api/employees", HTTP_PUT, handlePutEmployee);            // ربط PUT /api/employees بدالة التعديل
  server.on("/api/employees", HTTP_DELETE, handleDeleteEmployee);      // ربط DELETE /api/employees بدالة الحذف
  server.on("/api/employee", HTTP_GET, handleGetEmployee);             // ربط GET /api/employee بدالة بيانات موظف واحد
  server.onNotFound(handleNotFound);                                  // أي رابط مش معرّف يرد بـ 404
  server.begin();   // السيرفر بقى شغال ومستعد يستقبل الطلبات
}
