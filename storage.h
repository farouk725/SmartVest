/*
  =====================================================================================
   storage.h -- everything that must survive a reboot, kept on the ESP32's flash
  =====================================================================================
  Two small JSON files live in LittleFS (a lightweight filesystem built into the ESP32
  core -- no separate upload tool needed, it formats itself automatically the first
  time it's used):

    /settings.json   -- every adjustable threshold + the tilt calibration offsets
    /employees.json  -- the employee list, each one linked to a vest ID

  Both are tiny, so they're simply read into RAM at boot and rewritten whenever
  something changes.

  ملخص الملف: ده الملف المسؤول عن أي بيانات لازم تفضل محفوظة حتى لو الجهاز اتفصلت عنه
  الكهرباء وأعيد تشغيله. بيحفظ ملفين JSON صغيرين على LittleFS (ذاكرة فلاش دائمة، مش RAM):
  إعدادات الثريشهولدز + معايرة الميلان، وقايمة الموظفين. بيتم القراءة منهم في الإقلاع
  (boot) والكتابة فيهم كل ما حاجة تتغير.
  =====================================================================================
*/
#pragma once                     // الملف يتضمّن مرة واحدة بس في الكومبايل
#include <Arduino.h>              // أساسيات أردوينو (String, وغيرها)
#include <LittleFS.h>             // نظام الملفات الدائم على فلاش الـ ESP32
#include <ArduinoJson.h>          // مكتبة قراءة/كتابة JSON
#include <vector>                 // std::vector لتخزين قايمة الموظفين بحجم متغير
#include "config.h"               // الثوابت الافتراضية وأسماء الملفات

// ----------------------------- data model -----------------------------

// كل الثريشهولدز وقيم المعايرة اللي ممكن تتغير من تاب الـ Settings، وبتُحفظ/تُقرأ من settings.json
struct Settings {
  float tempAlarmC      = DEFAULT_TEMP_ALARM_C;       // درجة الحرارة اللي يشتغل الإنذار عندها (تبدأ بالقيمة الافتراضية)
  float fanAutoTempC     = DEFAULT_FAN_AUTO_TEMP_C;    // درجة الحرارة اللي تشغّل المروحة أوتوماتيك
  int   mq2Threshold     = DEFAULT_MQ2_THRESHOLD;      // ثريشهولد الغاز/الدخان
  int   mq135Threshold   = DEFAULT_MQ135_THRESHOLD;    // ثريشهولد جودة الهواء
  float tiltThresholdDeg = DEFAULT_TILT_THRESHOLD_DEG; // أقصى ميلان مسموح قبل ما يعتبر خطر
  float tiltOffsetPitch  = 0.0;    // قيمة الـ pitch وقت آخر معايرة (تعتبر "الوضع الطبيعي") -- 0 لحد ما يتم معايرة
  float tiltOffsetRoll   = 0.0;    // قيمة الـ roll وقت آخر معايرة
};

// بيانات الموظف الواحد -- vestId بيحدد أنهي فيست فيزيائي هو لابسه (مفيد لو في أكتر من فيست بعدين)
struct Employee {
  int    id;         // رقم تعريف فريد للموظف (يتولد تلقائي عند الإضافة)
  String name;       // اسم الموظف
  String position;   // الوظيفة/المنصب
  String vestId;      // كود الفيست المتحدد لهذا الموظف
};

// المتغيرات العامة (Global) اللي بيستخدمها باقي الملفات مباشرة
Settings settings;                 // نسخة الإعدادات الحالية في الـ RAM (اللي الكود كله بيقرا منها)
std::vector<Employee> employees;   // قايمة الموظفين الحالية في الـ RAM
int nextEmployeeId = 1;            // الـ ID اللي هيتاخد للموظف الجديد اللي هييجي (بيزيد واحد كل إضافة)

// ----------------------------- settings I/O -----------------------------

// بيكتب كل الإعدادات الحالية (settings) من الـ RAM لملف settings.json على الفلاش
void saveSettings() {
  JsonDocument doc;                                  // إنشاء مستند JSON فاضي في الذاكرة
  doc["tempAlarmC"]      = settings.tempAlarmC;       // حفظ درجة حرارة الإنذار
  doc["fanAutoTempC"]    = settings.fanAutoTempC;     // حفظ درجة حرارة تشغيل المروحة
  doc["mq2Threshold"]    = settings.mq2Threshold;     // حفظ ثريشهولد الغاز
  doc["mq135Threshold"]  = settings.mq135Threshold;   // حفظ ثريشهولد جودة الهواء
  doc["tiltThresholdDeg"]= settings.tiltThresholdDeg; // حفظ ثريشهولد الميلان
  doc["tiltOffsetPitch"] = settings.tiltOffsetPitch;  // حفظ قيمة معايرة الـ pitch
  doc["tiltOffsetRoll"]  = settings.tiltOffsetRoll;   // حفظ قيمة معايرة الـ roll

  File f = LittleFS.open(SETTINGS_FILE, "w");   // فتح الملف للكتابة (w = write، بيمسح القديم ويكتب جديد)
  if (!f) return;                                // فشل فتح الملف -- نوقف هنا من غير كرش
  serializeJson(doc, f);                          // تحويل الـ JSON لنص وكتابته في الملف مباشرة
  f.close();                                       // قفل الملف (مهم عشان البيانات تتحفظ فعلياً على الفلاش)
}

// بيقرا settings.json من الفلاش ويحمّل القيم في settings (بيتنادى عليها في setup() عند الإقلاع)
void loadSettings() {
  if (!LittleFS.exists(SETTINGS_FILE)) {    // الملف غير موجود؟ (يعني أول تشغيل للجهاز)
    saveSettings(); // الملف مش موجود (أول تشغيل) -- نكتب القيم الافتراضية عشان يكون موجود بعد كده
    return;                                  // نرجع فوراً، مفيش حاجة تانية نعملها
  }
  File f = LittleFS.open(SETTINGS_FILE, "r");   // فتح الملف للقراءة فقط (r = read)
  if (!f) return;                                // فشل الفتح -- نوقف ونسيب القيم الافتراضية
  JsonDocument doc;                               // مستند JSON فاضي هنحمّل فيه محتوى الملف
  DeserializationError err = deserializeJson(doc, f);   // قراءة وتحليل محتوى الملف كـ JSON
  f.close();                                       // قفل الملف فوراً بعد القراءة
  if (err) return;   // الملف اتبعج أو فاضي -- نسيب القيم الافتراضية زي ما هي من غير تعديل

  // عملية "|" هنا معناها: استخدم القيمة من الملف لو موجودة، وإلا رجّع للقيمة الافتراضية
  settings.tempAlarmC       = doc["tempAlarmC"]       | DEFAULT_TEMP_ALARM_C;        // تحميل درجة حرارة الإنذار
  settings.fanAutoTempC     = doc["fanAutoTempC"]      | DEFAULT_FAN_AUTO_TEMP_C;     // تحميل درجة حرارة المروحة
  settings.mq2Threshold     = doc["mq2Threshold"]      | DEFAULT_MQ2_THRESHOLD;       // تحميل ثريشهولد الغاز
  settings.mq135Threshold   = doc["mq135Threshold"]    | DEFAULT_MQ135_THRESHOLD;     // تحميل ثريشهولد جودة الهواء
  settings.tiltThresholdDeg = doc["tiltThresholdDeg"]  | DEFAULT_TILT_THRESHOLD_DEG;  // تحميل ثريشهولد الميلان
  settings.tiltOffsetPitch  = doc["tiltOffsetPitch"]   | 0.0;                          // تحميل معايرة الـ pitch
  settings.tiltOffsetRoll   = doc["tiltOffsetRoll"]    | 0.0;                          // تحميل معايرة الـ roll
}

// ----------------------------- employees I/O -----------------------------

// بيكتب قايمة الموظفين الحالية (employees) من الـ RAM لملف employees.json على الفلاش
void saveEmployees() {
  JsonDocument doc;                               // مستند JSON فاضي
  doc["nextId"] = nextEmployeeId;                  // حفظ آخر رقم ID متستخدم (عشان ما يتكررش بعد ريستارت)
  JsonArray arr = doc["employees"].to<JsonArray>();   // إنشاء مصفوفة "employees" جوه المستند
  for (auto &e : employees) {                      // المرور على كل موظف في القايمة الحالية
    JsonObject o = arr.add<JsonObject>();           // إضافة عنصر object جديد في المصفوفة لكل موظف
    o["id"]       = e.id;                           // حفظ الـ ID
    o["name"]     = e.name;                         // حفظ الاسم
    o["position"] = e.position;                     // حفظ الوظيفة
    o["vestId"]   = e.vestId;                       // حفظ كود الفيست
  }
  File f = LittleFS.open(EMPLOYEES_FILE, "w");   // فتح ملف الموظفين للكتابة
  if (!f) return;                                 // فشل الفتح -- نوقف
  serializeJson(doc, f);                           // كتابة الـ JSON في الملف
  f.close();                                        // قفل الملف
}

// بيقرا employees.json من الفلاش ويحمّل قايمة الموظفين في employees (بتتنادى في setup())
void loadEmployees() {
  employees.clear();   // تفضية القايمة الحالية في الـ RAM قبل التحميل (عشان ما يتكررش الموظفين)
  if (!LittleFS.exists(EMPLOYEES_FILE)) {   // الملف غير موجود (أول تشغيل)؟
    saveEmployees();  // أول تشغيل -- نكتب ملف فاضي عشان يكون موجود بعد كده
    return;            // نرجع فوراً
  }
  File f = LittleFS.open(EMPLOYEES_FILE, "r");   // فتح الملف للقراءة
  if (!f) return;                                  // فشل الفتح -- نوقف (تفضل القايمة فاضية)
  JsonDocument doc;                                 // مستند JSON فاضي
  DeserializationError err = deserializeJson(doc, f);   // قراءة وتحليل محتوى الملف
  f.close();                                         // قفل الملف
  if (err) return;   // فشل التحليل -- نوقف (تفضل القايمة فاضية)

  nextEmployeeId = doc["nextId"] | 1;              // استرجاع آخر ID متستخدم، أو 1 لو غير موجود
  JsonArray arr = doc["employees"].as<JsonArray>();   // قراءة مصفوفة الموظفين من الملف
  for (JsonObject o : arr) {                         // المرور على كل عنصر (موظف) في المصفوفة
    Employee e;                                       // إنشاء Employee جديد فاضي
    e.id       = o["id"] | 0;                          // قراءة الـ ID (0 لو مش موجود)
    e.name     = String((const char*)(o["name"] | ""));       // قراءة الاسم كنص
    e.position = String((const char*)(o["position"] | ""));    // قراءة الوظيفة كنص
    e.vestId   = String((const char*)(o["vestId"] | DEFAULT_VEST_ID));   // قراءة كود الفيست (أو الافتراضي لو غير موجود)
    employees.push_back(e);   // إضافة الموظف دا لقايمة employees في الـ RAM
  }
}

// بيدور على موظف بالـ ID ويرجع pointer له (أو nullptr لو مش موجود) -- مستخدمة في تعديل/عرض بيانات موظف
Employee* findEmployeeById(int id) {
  for (auto &e : employees) if (e.id == id) return &e;   // المرور على كل موظف، لو الـ ID متطابق رجّع pointer له فوراً
  return nullptr;   // لو خلصنا كل القايمة ومفيش تطابق، رجّع nullptr (يعني غير موجود)
}

// بتحذف موظف بالـ ID من القايمة، وبيحفظ القايمة الجديدة فوراً على الفلاش. بيرجع true لو لقى وحذف
bool deleteEmployeeById(int id) {
  for (size_t i = 0; i < employees.size(); i++) {   // المرور على القايمة بالـ index عشان نقدر نمسح بيه
    if (employees[i].id == id) {                     // لقينا الموظف المطلوب حذفه
      employees.erase(employees.begin() + i);          // حذف العنصر من الـ vector
      saveEmployees();                                  // حفظ القايمة الجديدة فوراً على الفلاش
      return true;                                      // نرجع true يعني الحذف نجح
    }
  }
  return false;   // لو خلصنا القايمة من غير ما نلاقي الموظف، نرجع false
}

// ----------------------------- storage bring-up -----------------------------

// بتتنادى مرة واحدة من setup() عند بدء تشغيل الجهاز -- بتجهز نظام الملفات وتحمّل كل البيانات المحفوظة
void initStorage() {
  // `true` بتعمل auto-format لـ LittleFS أول مرة يتستخدم، فمش محتاج خطوة إضافية
  // "ترفع صورة نظام ملفات" قبل أول تشغيل.
  LittleFS.begin(true);   // بدء تشغيل نظام الملفات LittleFS (وتهيئته أوتوماتيك لو أول مرة)
  loadSettings();           // تحميل الإعدادات المحفوظة من الفلاش للـ RAM
  loadEmployees();          // تحميل قايمة الموظفين المحفوظة من الفلاش للـ RAM
}
