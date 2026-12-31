/*
  =====================================================================================
   alarm.h -- the alarm state machine: what triggers it, how it sounds, how it stops
  =====================================================================================
  WHAT CAN TRIGGER AN ALARM
    - a fall / dangerous tilt (MPU6050, vs. the calibrated "normal" position)
    - temperature above the Settings-tab threshold
    - combustible gas/smoke above threshold (MQ-2)
    - toxic/air-quality gas above threshold (MQ-135)
    - flame detected
    - the emergency button pressed (manual panic trigger)
    - a "Test Alarm" sent from the website (clearly tagged as a test)

  HOW IT SOUNDS -- an escalating, non-continuous pattern (buzzer + LED together):
    stage 1 (0-5s):    slow, spaced-out beeps
    stage 2 (5-10s):   faster beeps
    stage 3 (10s+):    fastest, keeps going until it's stopped

  HOW IT STOPS
    - holding the physical emergency button down for 5 full continuous seconds
      always stops it, no matter what caused it
    - the website can also fully stop it (the "control everything" requirement) or
      snooze it for 1 minute -- if the snoozed condition is still true when the
      minute is up, it resumes (restarting from stage 1)
    - closing the pop-up with "x" does NOT stop the alarm, it only hides the pop-up;
      a small banner stays up so it's never silently missed

  Once stopped, a condition that is still active is "suppressed" (won't re-sound) --
  but it comes right back the instant it CLEARS and then crosses the threshold again,
  or if a brand new, different reason shows up.

  ملخص الملف: دا "عقل" الإنذار بالكامل. بيقرر: هل في حاجة غلط دلوقتي (من قراءات
  sensors.h)؟ هل الإنذار شغال؟ في أنهي مرحلة (1/2/3)؟ إزاي البازر والليد يومضوا؟ إزاي
  الزرار بيوقف الإنذار؟ وإزاي المروحة تتحكم أوتوماتيك أو يدوي. كل حاجة هنا
  non-blocking (معمولة بـ millis()) عشان الويب سيرفر يفضل يرد على الطلبات في نفس الوقت.
  =====================================================================================
*/
#pragma once                  // الملف يتضمّن مرة واحدة بس
#include <Arduino.h>           // أساسيات أردوينو
#include "config.h"            // الثوابت والأرقام
#include "storage.h"           // settings (الثريشهولدز)
#include "sensors.h"           // قراءات السينسورز الحية (g* globals)

// ----------------------------- الحالة العامة للإنذار -----------------------------
bool     gAlarmActive = false;    // في إنذار شغال دلوقتي؟
bool     gAlarmSnoozed = false;   // الإنذار متوقف مؤقتاً (Snooze) دلوقتي؟
unsigned long gSnoozeUntil = 0;   // الوقت (millis) اللي الـ Snooze هيخلص فيه
unsigned long gAlarmStartedAt = 0;// وقت بداية الإنذار الحالي (بنستخدمه لحساب أنهي مرحلة إحنا فيها)

uint8_t  gLatchedReasons = 0;     // أسباب "مقفولة" (REASON_MANUAL / REASON_TEST) -- ما بتتشالش إلا بـ stop صريح
uint8_t  gSuppressedReasons = 0;  // أسباب السينسورز اللي كانت شغالة وقت آخر توقيف (مش هتصوّت تاني لحد ما تمسح وترجع)

bool  gOutputBuzzerOn = false;    // الحالة الفعلية الحالية للبازر (on/off)
bool  gOutputLedOn = false;       // الحالة الفعلية الحالية للـ LED (on/off)

bool  _buttonPrevRaw = false;         // حالة الزرار في آخر مرة اتفحصت (عشان نلاحظ لحظة الضغط الجديدة)
unsigned long _buttonPressStart = 0;  // وقت بداية الضغطة المستمرة الحالية على الزرار
bool  _buttonStopFired = false;       // هل التوقيف بالزرار (5 ثواني) حصل خلال الضغطة الحالية (عشان ما يتكررش)

FanMode gFanMode = FAN_AUTO;   // وضع المروحة الحالي (أوتوماتيك / تشغيل إجباري / إيقاف إجباري)
bool    gFanRunning = false;   // المروحة شغالة فعلياً دلوقتي؟

// ----------------------------- helpers -----------------------------

// بتفحص كل السينسورز وترجع bitmask فيه كل الأسباب الشغالة دلوقتي (بدون أي اعتبار لو كانت متوقفة قبل كده)
static uint8_t computeActiveSensorReasons() {
  uint8_t mask = 0;   // نبدأ بـ bitmask فاضي (مفيش أي سبب)
  if (gFallDetected)                              mask |= REASON_FALL;    // لو في سقوط/ميلان خطر، نضيف بت السقوط
  if (!isnan(gTemp) && gTemp >= settings.tempAlarmC) mask |= REASON_TEMP;  // لو الحرارة عالية (وقراءتها صحيحة)، نضيف بت الحرارة
  if (gMQ2Raw   >= settings.mq2Threshold)          mask |= REASON_MQ2;    // لو الغاز/الدخان عالي، نضيف بت MQ2
  if (gMQ135Raw >= settings.mq135Threshold)        mask |= REASON_MQ135;  // لو جودة الهواء وحشة، نضيف بت MQ135
  if (gFlameDetected)                              mask |= REASON_FLAME;  // لو في حريقة، نضيف بت الفليم
  return mask;   // رجوع الـ bitmask الكامل بكل الأسباب الشغالة
}

// بتكتب الحالة الفعلية على البينات (البازر والليد) حسب البولاريتي بتاعة كل مودول
static void setOutputs(bool buzzerOn, bool ledOn) {
  gOutputBuzzerOn = buzzerOn;   // تحديث متغير حالة البازر
  gOutputLedOn = ledOn;         // تحديث متغير حالة الليد
  digitalWrite(PIN_BUZZER, buzzerOn == BUZZER_ACTIVE_HIGH ? HIGH : LOW);   // كتابة الحالة الفعلية على رجل البازر
  digitalWrite(PIN_LED,    ledOn    == LED_ACTIVE_HIGH    ? HIGH : LOW);   // كتابة الحالة الفعلية على رجل الليد
}

// بتقفل البازر والليد بس (shortcut)
static void silenceOutputsOnly() {
  setOutputs(false, false);   // تقفيل البازر والليد مع بعض
}

// بتوقف أي إنذار شغال دلوقتي بالكامل، لأي سبب كان (زرار، ويبسايت، أو أوتوماتيك).
// الأسباب اللي لسه شغالة (مثلاً الحرارة لسه عالية) بتتحط في "suppressed" عشان ما ترجعش
// تصوّت فوراً تاني -- لكنها هترجع تصوّت لو القيمة رجعت طبيعية وبعدين تجاوزت الثريشهولد تاني.
static void stopAlarmNow() {
  uint8_t stillActive = computeActiveSensorReasons();   // نحسب أي أسباب لسه شغالة فعلياً دلوقتي
  gSuppressedReasons |= stillActive;    // نضيفهم لقايمة الأسباب "المتوقفة" (مش هيصوتوا تاني فوراً)
  gLatchedReasons = 0;                   // مسح كل الأسباب المقفولة (manual/test)
  gAlarmActive = false;                  // الإنذار بقى متوقف
  gAlarmSnoozed = false;                 // مفيش snooze شغال كمان
  silenceOutputsOnly();                  // تقفيل البازر والليد فعلياً
}

// بتبدأ (أو تعيد تشغيل) الإنذار من المرحلة 1 وبتسجل وقت البداية
static void startOrRestartAlarm() {
  gAlarmActive = true;         // الإنذار بقى شغال
  gAlarmSnoozed = false;        // مفيش snooze (لو كان شغال قبل كده بيلغى)
  gAlarmStartedAt = millis();   // تسجيل وقت البداية (عشان حساب المرحلة التصاعدية)
}

// بتتنادى لما الزرار يتضغط -- بتسجل السبب "manual" وتبدأ الإنذار لو لسه مش شغال
void triggerManualAlarm() {
  gLatchedReasons |= REASON_MANUAL;       // تسجيل سبب "ضغطة يدوية" كسبب مقفول
  if (!gAlarmActive) startOrRestartAlarm();   // لو مفيش إنذار شغال، شغّله من جديد
}

// بتتنادى لما تدوس "Test Alarm" من الويبسايت -- نفس الشيء بس بسبب "test"
void triggerTestAlarm() {
  gLatchedReasons |= REASON_TEST;         // تسجيل سبب "تجربة" كسبب مقفول
  if (!gAlarmActive) startOrRestartAlarm();   // لو مفيش إنذار شغال، شغّله
}

// بتتنادى لما تدوس "Snooze" من البوب أب -- بتقفل الصوت/النور لمدة دقيقة واحدة (SNOOZE_DURATION_MS)
void snoozeAlarm() {
  if (!gAlarmActive) return;    // لو مفيش إنذار شغال أصلاً، مفيش حاجة نعملها
  gAlarmSnoozed = true;          // تفعيل حالة التأجيل
  gSnoozeUntil = millis() + SNOOZE_DURATION_MS;   // حساب وقت انتهاء التأجيل (دلوقتي + دقيقة)
  silenceOutputsOnly();          // تقفيل البازر والليد فوراً
}

// بتتنادى لما تدوس "Stop Alarm" من الويبسايت -- نفس تأثير الزرار (5 ثواني) بس من بعيد
void adminStopAlarm() {
  stopAlarmNow();   // توقيف كامل للإنذار (نفس دالة توقيف الزرار)
}

// ----------------------------- manual component control -----------------------------
// التحكم اليدوي في الليد/البازر من الويبسايت بيشتغل بس لما مفيش إنذار شغال -- لو في إنذار
// شغال، نمط التصعيد في updateAlarmPattern() بقى هو المتحكم الوحيد في المخرجات التنين.
unsigned long gTestBeepUntil = 0;   // وقت انتهاء بييب التجربة القصير (manualBuzzerTest)، 0 = مفيش بييب تجربة شغال

// تشغيل/تقفيل الليد يدوياً من الويبسايت -- بترجع false لو فيه إنذار شغال (مرفوض لأن الإنذار بيتحكم في المخرجات)
bool manualSetLed(bool on) {
  if (gAlarmActive) return false;        // الإنذار شغال -- مرفوض، هو المتحكم الوحيد في المخرجات دلوقتي
  setOutputs(gOutputBuzzerOn, on);        // تحديث الليد بس، مع إبقاء حالة البازر زي ما هي
  return true;                            // العملية نجحت
}

// بييب تجربة قصيرة (300 مللي ثانية) للبازر من الويبسايت، للتأكد إنه شغال
bool manualBuzzerTest() {
  if (gAlarmActive) return false;        // الإنذار شغال -- مرفوض
  setOutputs(true, gOutputLedOn);         // تشغيل البازر، مع إبقاء حالة الليد زي ما هي
  gTestBeepUntil = millis() + 300UL;      // تحديد وقت إيقاف البييب (بعد 300 ملي ثانية من دلوقتي)
  return true;                            // العملية نجحت
}

// بتتفحص كل loop() -- بتقفل البييب التجريبي أوتوماتيك بعد ما وقته يخلص (non-blocking، من غير delay())
static void updateManualTestBeep() {
  if (gTestBeepUntil && millis() >= gTestBeepUntil) {   // في بييب تجربة شغال، وعدى وقته؟
    gTestBeepUntil = 0;                    // نصفّر المتغير (مفيش بييب تجربة شغال دلوقتي)
    if (!gAlarmActive) setOutputs(false, gOutputLedOn);   // لو مفيش إنذار شغال، نقفل البازر بس (نسيب الليد زي ما هو)
  }
}

// بترجع كل أسباب الإنذار الشغالة دلوقتي (اللي هتظهر في الويبسايت): أسباب السينسورز اللي لسه
// مش متوقفة (suppressed) + الأسباب المقفولة (manual/test)
uint8_t currentAlarmReasons() {
  uint8_t sensorNow = computeActiveSensorReasons() & ~gSuppressedReasons;   // أسباب السينسورز الشغالة واللي مش متوقفة
  return sensorNow | gLatchedReasons;   // دمج أسباب السينسورز مع الأسباب المقفولة (manual/test)
}

// ----------------------------- button (hardware) -----------------------------
// بتتفحص كل loop() -- بتتابع حالة الزرار الفيزيائي: أول ضغطة بتشغل إنذار طوارئ، والاستمرار
// في الضغط لمدة BUTTON_HOLD_STOP_MS (5 ثواني) بيوقف أي إنذار شغال (لأي سبب كان).
static void updateButton() {
  bool raw = gButtonRaw;   // قراءة حالة الزرار الحالية (من sensors.h)

  if (raw && !_buttonPrevRaw) {   // الزرار مضغوط دلوقتي، وكان مش مضغوط قبل كده (يعني ضغطة جديدة)
    // ضغطة جديدة لسه بدأت -- دايماً بتأكد/تشغل إنذار الطوارئ
    _buttonPressStart = millis();   // تسجيل وقت بداية الضغطة
    _buttonStopFired = false;        // إعادة ضبط علامة "التوقيف حصل" لهذه الضغطة الجديدة
    triggerManualAlarm();            // تشغيل/تأكيد إنذار الطوارئ اليدوي
  }

  if (raw) {   // الزرار لسه مضغوط دلوقتي
    // الزرار لسه مضغوط -- نشوف لو عدى 5 ثواين مستمرة
    if (!_buttonStopFired && (millis() - _buttonPressStart) >= BUTTON_HOLD_STOP_MS) {   // عدى الوقت المطلوب ولسه ماوقفناش؟
      stopAlarmNow();          // توقيف أي إنذار شغال بالكامل
      _buttonStopFired = true;   // عشان ما نكررش التوقيف كل مرة طول ما هو لسه مضغوط
    }
  } else {   // الزرار مش مضغوط دلوقتي
    // الزرار مرفوع -- نصفّر كل شيء استعداداً للضغطة الجاية
    _buttonPressStart = 0;    // تصفير وقت بداية الضغطة
    _buttonStopFired = false;  // تصفير علامة التوقيف
  }

  _buttonPrevRaw = raw;   // تسجيل الحالة الحالية عشان نقارنها في المرة الجاية
}

// ----------------------------- fan (auto + manual) -----------------------------
// بتتفحص كل loop() -- بتقرر المروحة تشتغل ولا تقف، حسب الوضع (auto/manual) وبهامش حراري
// (hysteresis) عشان ما تفتحش وتقفل بسرعة عند حد الحرارة بالظبط.
static void updateFan() {
  bool shouldRun;   // متغير مؤقت: المروحة المفروض تشتغل ولا لأ
  switch (gFanMode) {   // بنفحص وضع المروحة الحالي
    case FAN_MANUAL_ON:  shouldRun = true;  break;    // وضع تشغيل إجباري -- تشتغل دايماً
    case FAN_MANUAL_OFF: shouldRun = false; break;    // وضع إيقاف إجباري -- تقف دايماً
    default: { // FAN_AUTO -- مع هامش حراري (hysteresis) عشان ما تلغوشيش عند حافة الثريشهولد
      if (isnan(gTemp)) { shouldRun = gFanRunning; break; }   // لسه مفيش قراءة حرارة صحيحة -- سيبها زي ما هي
      if (gFanRunning) shouldRun = gTemp >= (settings.fanAutoTempC - FAN_TEMP_HYSTERESIS_C);   // لو شغالة، تفضل شغالة لحد ما الحرارة تنزل تحت الهامش
      else             shouldRun = gTemp >= settings.fanAutoTempC;   // لو مقفولة، تشتغل بس لما الحرارة توصل الثريشهولد بالظبط
    }
  }
  if (shouldRun != gFanRunning) {   // لو الحالة المطلوبة اختلفت عن الحالة الفعلية الحالية
    gFanRunning = shouldRun;         // تحديث متغير حالة المروحة
    // RELAY_ACTIVE_LOW: الريلاي بيشتغل (المروحة ON) لما الرجل تتحط LOW.
    bool pinHigh = RELAY_ACTIVE_LOW ? !shouldRun : shouldRun;   // حساب الحالة الفعلية للرجل حسب بولاريتي الريلاي
    digitalWrite(PIN_RELAY_FAN, pinHigh ? HIGH : LOW);           // كتابة الحالة الفعلية على رجل الريلاي
  }
}

// ----------------------------- alarm state + sound pattern -----------------------------

// بتتفحص كل loop() -- بتقرر لو الإنذار المفروض يكون شغال ولا لأ، وبتتعامل مع بداية/نهاية
// الإنذار، وكذلك مع انتهاء مدة الـ Snooze.
static void updateAlarmState() {
  // نشيل "التوقيف" (suppression) عن أي سبب رجع لوضعه الطبيعي (يعني مبقاش شغال)
  gSuppressedReasons &= computeActiveSensorReasons();   // نحتفظ بس بالأسباب المتوقفة اللي لسه شغالة فعلياً

  uint8_t unsuppressedSensor = computeActiveSensorReasons() & ~gSuppressedReasons;   // أسباب السينسورز الشغالة واللي مش متوقفة
  bool shouldBeActive = (gLatchedReasons != 0) || (unsuppressedSensor != 0);   // الإنذار المفروض يكون شغال لو في أي سبب حقيقي

  if (shouldBeActive && !gAlarmActive) {   // في سبب شغال، بس الإنذار مش شغال دلوقتي
    startOrRestartAlarm();   // في سبب جديد/غير متوقف -- شغّل الإنذار
  } else if (!shouldBeActive && gAlarmActive) {   // مفيش سبب شغال، بس الإنذار شغال دلوقتي
    // مفيش أي سبب شغال دلوقتي (كل شيء رجع طبيعي) -- قفّل الإنذار بهدوء
    gAlarmActive = false;     // إيقاف الإنذار
    gAlarmSnoozed = false;    // إلغاء أي snooze
    silenceOutputsOnly();    // تقفيل البازر والليد
  }

  if (gAlarmActive && gAlarmSnoozed && millis() >= gSnoozeUntil) {   // الإنذار متأجل ووقت التأجيل خلص
    // دقيقة الـ Snooze خلصت -- لو السبب لسه موجود، رجّع الإنذار من المرحلة 1 تاني
    gAlarmSnoozed = false;                     // إلغاء التأجيل
    if (shouldBeActive) startOrRestartAlarm();   // لو السبب لسه موجود، نرجّع الإنذار من المرحلة 1
  }
}

// بتتفحص كل loop() -- هي اللي فعلياً بتولّع/تقفل البازر والليد بنمط البييب التصاعدي (3 مراحل)
static void updateAlarmPattern() {
  // ملحوظة: المخرجات بتتقفل مرة واحدة بس، في لحظة تغيّر حالة الإنذار فعلياً (شوف
  // updateAlarmState()/snoozeAlarm()) -- مش هنا في كل loop، لأن لو عملناها هنا
  // هتبوّظ التحكم اليدوي في الليد/البازر لما مفيش إنذار شغال.
  if (!gAlarmActive || gAlarmSnoozed) return;   // مفيش إنذار شغال، أو هو متأجل -- مفيش حاجة نعملها

  unsigned long elapsed = millis() - gAlarmStartedAt;   // المدة اللي عدت من بداية الإنذار
  unsigned long onMs, offMs;   // مدة التشغيل والإيقاف للدورة الحالية (هتختلف حسب المرحلة)
  if (elapsed < ALARM_STAGE1_DURATION_MS) {
    onMs = ALARM_STAGE1_ON_MS; offMs = ALARM_STAGE1_OFF_MS;      // المرحلة 1: بطيء
  } else if (elapsed < ALARM_STAGE1_DURATION_MS + ALARM_STAGE2_DURATION_MS) {
    onMs = ALARM_STAGE2_ON_MS; offMs = ALARM_STAGE2_OFF_MS;      // المرحلة 2: أسرع
  } else {
    onMs = ALARM_STAGE3_ON_MS; offMs = ALARM_STAGE3_OFF_MS;      // المرحلة 3: أسرع حاجة ومستمر
  }

  // نحسب فين إحنا في دورة التشغيل/الإيقاف الحالية، ونقرر البازر/الليد المفروض يكونوا on ولا off
  unsigned long cyclePos = elapsed % (onMs + offMs);   // موضعنا الحالي داخل دورة واحدة (تشغيل+إيقاف)
  bool shouldBeOn = cyclePos < onMs;   // لو إحنا لسه في جزء "التشغيل" من الدورة
  if (shouldBeOn != gOutputBuzzerOn) setOutputs(shouldBeOn, shouldBeOn);   // لو الحالة المطلوبة اختلفت، نحدّث المخرجات فعلياً
}

// بتتنادى مرة واحدة من setup() -- بتهيّئ حالة الزرار الأولية عشان ما نعتبرش إقلاع الجهاز "ضغطة"
void initAlarmIO() {
  _buttonPrevRaw = gButtonRaw;   // تسجيل حالة الزرار الحالية كنقطة بداية (عشان ما نعتبرهاش ضغطة جديدة)
}

// الدالة الرئيسية اللي loop() بينادي عليها كل مرة -- بتشغل كل منطق الإنذار بالترتيب الصحيح
void updateAlarm() {
  updateButton();         // 1. فحص الزرار (تشغيل/توقيف)
  updateAlarmState();      // 2. تحديد لو الإنذار المفروض شغال ولا لأ
  updateAlarmPattern();    // 3. تشغيل نمط البييب التصاعدي لو الإنذار شغال
  updateManualTestBeep();  // 4. قفل بييب التجربة اليدوي لو وقته خلص
  updateFan();             // 5. تحديث حالة المروحة
}

// بترجع مرحلة الإنذار الحالية (1/2/3) للويبسايت -- 0 معناها مفيش إنذار شغال دلوقتي
uint8_t currentAlarmStage() {
  if (!gAlarmActive) return 0;   // مفيش إنذار شغال -- المرحلة 0
  unsigned long elapsed = millis() - gAlarmStartedAt;   // المدة اللي عدت من بداية الإنذار
  if (elapsed < ALARM_STAGE1_DURATION_MS) return 1;   // لسه في المرحلة 1
  if (elapsed < ALARM_STAGE1_DURATION_MS + ALARM_STAGE2_DURATION_MS) return 2;   // في المرحلة 2
  return 3;   // عدى الوقتين، يعني إحنا في المرحلة 3 (الأسرع)
}
