/*
  =====================================================================================
   web_pages.h -- the entire dashboard, as one big C++ string (PROGMEM)
  =====================================================================================
  The ESP32 has no filesystem full of .html/.css/.js files by default, so the whole
  page -- markup, styling and behavior -- is written out here as ONE long piece of
  text, baked straight into the firmware and kept in flash (PROGMEM) instead of RAM.
  web_server.h sends this exact text to the browser whenever someone opens
  http://192.168.4.1/. Nothing inside the R"rawliteral( ... )rawliteral" block is
  compiled as C++ -- it is sent to the browser byte for byte.

  Because the ESP32's Wi-Fi is a stand-alone access point with no internet uplink,
  everything here is 100% self-contained: no Google Fonts, no icon-font CDN, no
  external script. Every icon is a hand-drawn inline SVG symbol, and the font is
  the browser/OS's own system font.
  =====================================================================================
*/
#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en" dir="ltr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>Smart Vest &mdash; Safety Dashboard</title>
<style>
/* :root -- كل الألوان والمقاسات المشتركة في المكان الواحد (CSS variables) عشان
   لو عايز تغير لون أساسي للموقع تغيّره مرة واحدة هنا بس */
:root{
  --bg-0:#0a0e16; --bg-1:#0f1420; --bg-2:#141b2c;                /* ألوان الخلفية الأساسية (الأغمق للأفتح) */
  --card:rgba(24,30,46,.62); --card-solid:#171f30; --card-2:#1c2538;   /* ألوان خلفية الكروت (شفافة/صلبة/غامقة) */
  --border:rgba(255,255,255,.08); --border-hi:rgba(255,154,46,.5);     /* لون الحدود العادي والمميز (hover) */
  --text:#f1f4fa; --muted:#8c96ac; --muted-2:#616d87;              /* ألوان النص (أساسي/خافت/أخفت) */
  --accent:#ff8a1e; --accent-2:#ffb547; --blue:#4f8cff; --blue-2:#7c5cff;   /* الألوان المميزة (برتقالي/أزرق) */
  --green:#22c55e; --yellow:#eab308; --red:#ef4444;                /* ألوان الحالات (آمن/تحذير/خطر) */
  --shadow:0 10px 30px -10px rgba(0,0,0,.55);                      /* ظل عام للكروت */
  --ease:cubic-bezier(.22,1,.36,1);                                 /* منحنى الحركة المستخدم في كل الأنيميشنز */
}
*{box-sizing:border-box; -webkit-tap-highlight-color:transparent;}   /* حساب الأبعاد بشكل موحد + إزالة توهج اللمس */
html,body{height:100%;}                                               /* الصفحة تاخد ارتفاع الشاشة كامل */
body{
  margin:0; min-height:100%; color:var(--text);                       /* إزالة الهوامش الافتراضية + لون النص */
  font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Tahoma,Arial,sans-serif;   /* الخط الافتراضي (خط النظام) */
  background:var(--bg-0);                                              /* لون خلفية الصفحة */
  overflow-x:hidden; padding:16px; padding-bottom:56px;                 /* منع تمرير جانبي + حشو داخلي */
  position:relative;                                                    /* عشان عناصر الخلفية المتحركة تتمركز بالنسبة له */
}
::selection{background:var(--accent);color:#fff;}                     /* لون تحديد النص بالماوس */
::-webkit-scrollbar{width:10px;}                                        /* عرض شريط التمرير */
::-webkit-scrollbar-track{background:var(--bg-0);}                      /* خلفية مسار شريط التمرير */
::-webkit-scrollbar-thumb{background:#243049;border-radius:10px;}       /* شكل مقبض شريط التمرير */
::-webkit-scrollbar-thumb:hover{background:#33415f;}                    /* لون المقبض عند الـ hover */

/* ---------- icon system (inline SVG sprite, no emoji) ---------- */
/* نظام الأيقونات: كل الأيقونات SVG مرسومة يدوي ومدمجة في الصفحة (مفيش CDN خارجي
   لأن الراوتر دا شبكة أوفلاين بالكامل). .ic هو المقاس الافتراضي، والباقي أحجام مختلفة */
.ic{width:18px;height:18px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;flex-shrink:0;}   /* المقاس الافتراضي للأيقونة */
.ic-lg{width:22px;height:22px;}   /* أيقونة كبيرة (في العناوين) */
.ic-sm{width:14px;height:14px;}   /* أيقونة صغيرة */
.badge .ic{width:15px;height:15px;}   /* مقاس الأيقونة داخل شارة عنوان الكارت */
.comp-icon .ic{width:20px;height:20px;}   /* مقاس الأيقونة داخل دايرة قطعة الهاردوير (تاب Project Info) */
.tab-btn .ic{width:16px;height:16px;}   /* مقاس الأيقونة في زرار التاب */
.stat .ic{width:17px;height:17px;}   /* مقاس الأيقونة في كارت القراءة */

/* ---------- animated background ---------- */
/* الخلفية المتحركة: 3 دوايير ضبابية (blobs) بتتحرك ببطء في الخلفية عشان تعطي شكل
   بروفيشنال وحيوية للصفحة -- مجرد تجميل، ملهاش علاقة بأي داتا */
.bg-blob{position:fixed; border-radius:50%; filter:blur(70px); opacity:.32; z-index:0; pointer-events:none;}   /* شكل الدايرة الضبابية العام */
.bg-blob.b1{width:420px;height:420px; background:radial-gradient(circle,var(--accent),transparent 70%);   /* الدايرة الأولى (برتقالي) */
  top:-120px; right:-100px; animation:float1 16s ease-in-out infinite;}   /* موضعها وحركتها */
.bg-blob.b2{width:380px;height:380px; background:radial-gradient(circle,var(--blue-2),transparent 70%);   /* الدايرة الثانية (بنفسجي مزرق) */
  bottom:-140px; left:-120px; animation:float2 20s ease-in-out infinite;}   /* موضعها وحركتها */
.bg-blob.b3{width:260px;height:260px; background:radial-gradient(circle,var(--blue),transparent 70%);   /* الدايرة الثالثة (أزرق) */
  top:40%; left:50%; opacity:.16; animation:float3 24s ease-in-out infinite;}   /* موضعها وحركتها */
@keyframes float1{0%,100%{transform:translate(0,0) scale(1);}50%{transform:translate(-40px,40px) scale(1.12);}}   /* حركة الدايرة الأولى */
@keyframes float2{0%,100%{transform:translate(0,0) scale(1);}50%{transform:translate(40px,-30px) scale(1.1);}}   /* حركة الدايرة الثانية */
@keyframes float3{0%,100%{transform:translate(-50%,-50%) scale(1);}50%{transform:translate(-40%,-60%) scale(1.2);}}   /* حركة الدايرة الثالثة */
@media (prefers-reduced-motion: reduce){ .bg-blob{animation:none!important;} }   /* إيقاف الحركة لو المستخدم طالب تقليل الحركة */

.wrap{position:relative; z-index:1; max-width:620px; margin:0 auto;}   /* الحاوية الرئيسية لمحتوى الصفحة (عرض أقصى ومركزة) */

/* ---------- reveal animation ---------- */
/* أنيميشن الظهور: كل كارت/قسم بيظهر بحركة "طفو لأعلى + تلاشي دخول" بتأخير متدرج
   (d1 لحد d8) عشان العناصر تظهر واحد بعد الآخر مش كلها مرة واحدة */
@keyframes riseIn{ from{opacity:0; transform:translateY(16px);} to{opacity:1; transform:translateY(0);} }   /* تلاشي دخول مع طفو لأعلى */
.reveal{ animation:riseIn .6s var(--ease) both; }   /* تطبيق الأنيميشن على أي عنصر بكلاس reveal */
.d1{animation-delay:.02s;} .d2{animation-delay:.08s;} .d3{animation-delay:.14s;}   /* تأخيرات متدرجة للعناصر 1-3 */
.d4{animation-delay:.20s;} .d5{animation-delay:.26s;} .d6{animation-delay:.32s;}   /* تأخيرات متدرجة للعناصر 4-6 */
.d7{animation-delay:.38s;} .d8{animation-delay:.44s;}   /* تأخيرات متدرجة للعناصر 7-8 */

/* ---------- header / brand vest icon ---------- */
/* الهيدر: شعار الفيست (مرسوم بـ div/CSS مش صورة) + اسم المشروع + نقطة الاتصال
   النابضة (status-pill) اللي بتوري "متصل/غير متصل" بالجهاز */
header{display:flex; align-items:center; gap:14px; padding:4px 4px 16px; justify-content:space-between;}   /* صف الهيدر: الشعار على الشمال، نقطة الاتصال على اليمين */
.brand{display:flex; align-items:center; gap:12px;}   /* تجميع أيقونة الفيست مع اسم المشروع */
.vest-icon{width:46px;height:46px;position:relative; flex-shrink:0; filter:drop-shadow(0 4px 10px rgba(255,138,30,.4));}   /* حاوية شعار الفيست مع ظل */
.vest-icon .body{position:absolute; left:7px; top:6px; width:32px; height:34px;   /* جسم الفيست */
  background:linear-gradient(160deg,var(--accent-2),var(--accent));   /* تدرج لوني للجسم */
  clip-path:polygon(18% 0%,38% 0%,50% 14%,62% 0%,82% 0%,100% 16%,86% 100%,14% 100%,0% 16%);   /* قص الشكل عشان يبان كفيست حقيقي */
  animation:vestPulse 3.4s ease-in-out infinite;}   /* نبضة إضاءة خفيفة */
.vest-icon .stripe{position:absolute; left:7px; width:32px; height:4px; background:rgba(255,255,255,.88);   /* الشريط العاكس الأبيض */
  transform:rotate(0deg); border-radius:1px;}   /* بدون دوران، حواف مدورة شوية */
.vest-icon .stripe.s1{top:16px;}   /* موضع الشريط الأول */
.vest-icon .stripe.s2{top:25px;}   /* موضع الشريط الثاني */
.vest-icon .dot{position:absolute; right:9px; top:12px; width:5px; height:5px; border-radius:50%;   /* نقطة الإضاءة الصغيرة على الفيست */
  background:#fff; box-shadow:0 0 6px 2px rgba(255,255,255,.9); animation:dotBlink 1.6s ease-in-out infinite;}   /* توهج ورمش */
@keyframes vestPulse{0%,100%{filter:brightness(1);}50%{filter:brightness(1.12);}}   /* نبضة سطوع الفيست */
@keyframes dotBlink{0%,100%{opacity:1;}50%{opacity:.25;}}   /* رمشة النقطة */
h1{font-size:17px; margin:0; font-weight:800; letter-spacing:.2px; line-height:1.25;}   /* عنوان المشروع الرئيسي */
h1 .sub{display:block; font-size:11px; font-weight:600; color:var(--muted); letter-spacing:1.5px; text-transform:uppercase;}   /* السطر الفرعي الصغير فوق العنوان */
h1 .en{background:linear-gradient(90deg,#fff,var(--accent) 60%,var(--accent-2)); -webkit-background-clip:text;   /* تدرج لوني متحرك على النص */
  background-clip:text; color:transparent; background-size:200% auto; animation:shimmer 5s linear infinite;}   /* إخفاء لون النص الأصلي وتفعيل حركة التدرج */
@keyframes shimmer{to{background-position:200% center;}}   /* حركة التدرج اللوني على النص */

.status-pill{display:flex; align-items:center; gap:7px; background:var(--card); border:1px solid var(--border);   /* شكل كبسولة حالة الاتصال */
  padding:7px 12px; border-radius:999px; font-size:12px; color:var(--muted); backdrop-filter:blur(10px);   /* حشو وتمويه خلفية */
  transition:border-color .3s var(--ease);}   /* انتقال سلس لتغيّر لون الحدود */
.dot-pulse{width:8px;height:8px;border-radius:50%;background:var(--green); box-shadow:0 0 0 0 rgba(34,197,94,.6);   /* نقطة خضراء نابضة (متصل) */
  animation:pulseDot 1.8s ease-out infinite;}   /* تكرار نبضة التوهج */
.dot-pulse.off{background:var(--red); animation:pulseDotRed 1.2s ease-out infinite;}   /* نقطة حمراء نابضة (غير متصل) */
@keyframes pulseDot{0%{box-shadow:0 0 0 0 rgba(34,197,94,.55);}70%{box-shadow:0 0 0 7px rgba(34,197,94,0);}100%{box-shadow:0 0 0 0 rgba(34,197,94,0);}}   /* توهج دائري أخضر يتوسع ويتلاشى */
@keyframes pulseDotRed{0%{box-shadow:0 0 0 0 rgba(239,68,68,.6);}70%{box-shadow:0 0 0 7px rgba(239,68,68,0);}100%{box-shadow:0 0 0 0 rgba(239,68,68,0);}}   /* توهج دائري أحمر يتوسع ويتلاشى */

.safety-bar{height:5px;border-radius:4px;margin-bottom:18px;   /* الشريط الزخرفي الرفيع تحت الهيدر */
  background:repeating-linear-gradient(135deg,var(--accent) 0 10px, #1a140c 10px 20px);   /* نقشة مخططة متكررة */
  opacity:.85; box-shadow:0 2px 12px -2px rgba(255,138,30,.35);}   /* شفافية خفيفة وظل */

/* ---------- tab nav ---------- */
/* شريط التابات (Dashboard/Employees/Settings/Project Info) -- .tabpage.active
   بس هي اللي بتظهر، والباقي display:none، والتبديل بينهم بيحصل بجافاسكريبت showTab() */
.tabs{display:flex; gap:6px; background:var(--card); border:1px solid var(--border); border-radius:14px;   /* حاوية شريط التابات */
  padding:5px; margin-bottom:18px; backdrop-filter:blur(14px); overflow-x:auto;}   /* حشو وتمويه + تمرير أفقي لو التابات زادت */
.tab-btn{flex:1; padding:11px 6px; border:none; border-radius:10px; background:transparent; color:var(--muted);   /* شكل زرار التاب غير المفعّل */
  font-weight:700; font-size:12.5px; cursor:pointer; font-family:inherit; transition:all .3s var(--ease);   /* خط وانتقال سلس */
  display:inline-flex; align-items:center; justify-content:center; gap:5px; white-space:nowrap;}   /* توسيط الأيقونة مع النص */
.tab-btn.active{background:linear-gradient(135deg,var(--accent),var(--accent-2)); color:#1a1205;   /* تلوين التاب المفعّل بالبرتقالي */
  box-shadow:0 6px 16px -6px rgba(255,138,30,.5);}   /* ظل برتقالي للتاب المفعّل */
.tab-btn:not(.active):hover{color:var(--text); background:rgba(255,255,255,.04);}   /* تمييز خفيف عند تمرير الماوس على تاب غير مفعّل */
.tabpage{display:none;}   /* كل صفحة تاب مخفية افتراضياً */
.tabpage.active{display:block;}   /* صفحة التاب المفعّل هي الوحيدة الظاهرة */

/* ---------- alarm banner ---------- */
/* البانر العريض اللي فوق الداشبورد -- لونه بيتغير حسب الحالة: أخضر (آمن)، أحمر
   مع رعشة (ALARM شغال)، أصفر (SNOOZED/مؤجل). .reopen-pill هو الزرار الصغير اللي
   بيظهر لو قفلت البوب أب بس الإنذار لسه شغال */
.banner{position:relative; overflow:hidden; border-radius:18px; padding:20px 18px; text-align:center;   /* شكل البانر العام */
  font-size:17px; font-weight:800; margin-bottom:16px; color:#fff; border:1px solid var(--border);   /* خط عريض ولون نص أبيض */
  transition:background .45s var(--ease), box-shadow .45s var(--ease); box-shadow:var(--shadow);   /* انتقال سلس للون عند تغيّر الحالة */
  background:linear-gradient(135deg,#0f7a3c,#15a04b); box-shadow:0 10px 30px -8px rgba(21,160,75,.5);   /* اللون الافتراضي (أخضر = آمن) */
  display:flex; align-items:center; justify-content:center; gap:10px;}   /* توسيط الأيقونة مع النص */
.banner .icon{display:inline-flex; transition:transform .3s var(--ease);}   /* أيقونة البانر */
.banner.ALARM{background:linear-gradient(135deg,#7a1414,#c62828); box-shadow:0 10px 34px -6px rgba(198,40,40,.65);   /* لون أحمر لحالة الإنذار */
  animation:dangerShake 1s var(--ease) infinite;}   /* رعشة مستمرة طول ما الإنذار شغال */
.banner.ALARM .icon{animation:ring .45s ease-in-out infinite;}   /* الأيقونة بترن (تتأرجح) وقت الإنذار */
.banner.SNOOZED{background:linear-gradient(135deg,#8a6208,#d99a0b); box-shadow:0 10px 30px -8px rgba(217,154,11,.55);}   /* لون أصفر لحالة التأجيل */
@keyframes dangerShake{0%,100%{transform:translateX(0);}20%{transform:translateX(-3px);}40%{transform:translateX(3px);}   /* رعشة أفقية */
  60%{transform:translateX(-2px);}80%{transform:translateX(2px);}}   /* باقي خطوات الرعشة */
@keyframes ring{0%,100%{transform:rotate(-12deg);}50%{transform:rotate(12deg);}}   /* تأرجح دوراني للأيقونة */
.banner small{display:block; font-size:11px; font-weight:600; opacity:.85; margin-top:2px; letter-spacing:.3px;}   /* السطر الصغير تحت نص البانر */

.reopen-pill{display:none; align-items:center; gap:8px; background:linear-gradient(135deg,#7a1414,#c62828);   /* الزرار الصغير لإعادة فتح بوب أب الإنذار */
  color:#fff; border:none; border-radius:999px; padding:10px 16px; font-weight:700; font-size:12.5px;   /* شكل كبسولة حمراء */
  margin:0 auto 16px; cursor:pointer; box-shadow:0 8px 20px -6px rgba(198,40,40,.6); animation:estopGlow 2.2s ease-in-out infinite;}   /* توهج نابض (ملحوظة: estopGlow غير معرّف في keyframes لكنه موروث من نسخة سابقة) */
.reopen-pill.show{display:flex;}   /* إظهار الزرار فقط لما يتفعّل الكلاس show */

/* ---------- sensor grid ---------- */
/* شبكة كروت قراءات السينسورز في الداشبورد (حرارة، رطوبة، هواء، غاز، حريقة، ميلان،
   زرار). .ok/.bad بيلونوا شريط فوق الكارت أخضر/أحمر حسب لو القيمة طبيعية أو خطر */
.grid{display:grid; grid-template-columns:repeat(auto-fit,minmax(132px,1fr)); gap:10px; margin-bottom:16px;}   /* شبكة كروت القراءات، تتكيف حسب عرض الشاشة */
.stat{background:var(--card); border:1px solid var(--border); border-radius:14px; padding:13px 12px; text-align:left;   /* شكل كارت القراءة الواحد */
  backdrop-filter:blur(14px); transition:transform .3s var(--ease), border-color .3s; position:relative; overflow:hidden;}   /* تمويه خلفية وانتقال سلس */
.stat::before{content:""; position:absolute; inset:0 0 auto 0; height:3px;   /* الشريط الرفيع فوق الكارت */
  background:linear-gradient(90deg,var(--accent),var(--accent-2)); opacity:.8;}   /* لونه الافتراضي برتقالي */
.stat.ok::before{background:linear-gradient(90deg,var(--green),#4ade80);}   /* لون الشريط أخضر لو القيمة طبيعية */
.stat.bad::before{background:linear-gradient(90deg,var(--red),#f87171);}   /* لون الشريط أحمر لو القيمة خطر */
.stat:hover{transform:translateY(-3px); border-color:var(--border-hi);}   /* رفع خفيف للكارت عند تمرير الماوس */
.stat .label{color:var(--muted); font-size:11px; margin-bottom:7px; font-weight:600; display:flex; align-items:center; gap:6px;}   /* اسم القراءة (زي "Temperature") */
.stat .value{font-size:19px; font-weight:800; font-variant-numeric:tabular-nums;}   /* القيمة الرقمية الكبيرة */
.stat .sub{font-size:11px; margin-top:3px; font-weight:700;}   /* السطر الفرعي تحت القيمة */
.stat .sub.ok{color:var(--green);} .stat .sub.bad{color:var(--red);} .stat .sub.neutral{color:var(--muted);}   /* ألوان السطر الفرعي حسب الحالة */

/* ---------- cards ---------- */
/* الشكل العام لأي "كارت" في الموقع (خلفية شبه شفافة + حدود + ظل) -- مستخدم في كل التابات */
.card{background:var(--card); border:1px solid var(--border); border-radius:18px; padding:16px; margin-bottom:16px;   /* الشكل العام لأي كارت/قسم في الصفحة */
  backdrop-filter:blur(14px); box-shadow:var(--shadow); transition:border-color .35s var(--ease), transform .35s var(--ease);}   /* تمويه وظل وانتقال سلس */
.card:hover{border-color:var(--border-hi);}   /* تمييز حدود الكارت عند تمرير الماوس */
.card h2{font-size:13.5px; margin:0 0 13px; color:var(--text); font-weight:700; display:flex; align-items:center; gap:8px;}   /* عنوان الكارت */
.card h2 .badge{width:26px;height:26px;border-radius:9px; display:flex; align-items:center; justify-content:center;   /* الشارة الصغيرة الملونة قبل عنوان الكارت */
  background:linear-gradient(135deg,var(--accent),var(--accent-2)); color:#1a1205; flex-shrink:0;   /* خلفية متدرجة برتقالية */
  box-shadow:0 4px 12px -2px rgba(255,138,30,.5);}   /* ظل برتقالي خفيف للشارة */

/* ---------- segmented control (fan mode) ---------- */
/* مفتاح مقسّم 3 خيارات (Auto/On/Off) بتاع المروحة -- الخيار المفعّل بيتلوّن بالأزرق */
.segmented{display:flex; background:var(--card-2); border:1px solid var(--border); border-radius:12px; padding:4px; gap:4px;}   /* حاوية مفتاح المروحة المقسّم */
.segmented button{flex:1; padding:10px 4px; border:none; border-radius:9px; background:transparent; color:var(--muted);   /* شكل خيار واحد غير مفعّل */
  font-weight:700; font-size:12.5px; cursor:pointer; font-family:inherit; transition:all .25s var(--ease);   /* انتقال سلس */
  display:flex; align-items:center; justify-content:center; gap:5px;}   /* توسيط الأيقونة مع النص */
.segmented button.active{background:linear-gradient(135deg,var(--blue),var(--blue-2)); color:#fff;   /* تلوين الخيار المفعّل بالأزرق */
  box-shadow:0 4px 12px -4px rgba(79,140,255,.5);}   /* ظل أزرق للخيار المفعّل */
.row{display:flex; gap:10px; align-items:center; margin-bottom:12px; flex-wrap:wrap;}   /* صف عادي من عناصر التحكم */
.row:last-child{margin-bottom:0;}   /* آخر صف بدون هامش سفلي */
.row-label{font-size:12.5px; font-weight:700; color:var(--text); display:flex; align-items:center; gap:7px; margin-bottom:8px;}   /* عنوان صف التحكم (زي "Fan") */
.row-label .ic{color:var(--accent);}   /* لون أيقونة عنوان الصف برتقالي */
.ctrl-block{margin-bottom:14px; padding-bottom:14px; border-bottom:1px dashed var(--border);}   /* فاصل منقط بين كل مجموعة تحكم */
.ctrl-block:last-child{margin-bottom:0; padding-bottom:0; border-bottom:none;}   /* آخر مجموعة بدون فاصل */
.ctrl-state{font-size:11.5px; color:var(--muted); margin-top:6px;}   /* سطر عرض الحالة الحالية (زي "Fan: OFF") */
.ctrl-state b{color:var(--text);}   /* القيمة المظللة داخل سطر الحالة */

/* buttons -- شكل كل الأزرار في الموقع (عادي/primary/danger/warn/ghost) + تأثير
   الـ ripple (الدايرة البيضاء اللي بتتوسع لما تدوس على زرار) */
.btns{display:flex; gap:8px; flex-wrap:wrap;}   /* صف من الأزرار جنب بعض */
button{position:relative; overflow:hidden; flex:1; padding:14px 6px; border:1px solid var(--border);   /* الشكل الأساسي لأي زرار */
  border-radius:12px; font-size:13.5px; font-weight:700; background:var(--card-2); color:var(--text);   /* خط ولون النص */
  cursor:pointer; user-select:none; -webkit-user-select:none; touch-action:manipulation;   /* منع تحديد النص عند الضغط المتكرر */
  transition:transform .15s var(--ease), background .25s var(--ease), border-color .25s var(--ease), box-shadow .25s var(--ease);   /* انتقالات سلسة لكل التأثيرات */
  font-family:inherit; display:inline-flex; align-items:center; justify-content:center; gap:7px; min-width:fit-content;}   /* توسيط الأيقونة مع النص */
button:hover{transform:translateY(-2px); border-color:var(--border-hi); box-shadow:0 8px 18px -8px rgba(255,138,30,.35);}   /* رفع خفيف عند تمرير الماوس */
button:active{transform:translateY(0) scale(.96); transition-duration:.05s;}   /* تصغير بسيط عند الضغط فعلياً */
button:disabled{opacity:.4; cursor:not-allowed; transform:none!important;}   /* شكل الزرار المعطّل */
button.primary{background:linear-gradient(135deg,var(--accent),var(--accent-2)); color:#1a1205; border:none;}   /* الزرار الأساسي (برتقالي بارز) */
button.primary:hover{box-shadow:0 10px 22px -8px rgba(255,138,30,.55);}   /* ظل أقوى للزرار الأساسي عند الـ hover */
button.danger{background:#2a1414; border-color:rgba(239,68,68,.35);}   /* زرار الخطر (أحمر غامق) */
button.danger:hover{border-color:rgba(239,68,68,.6); box-shadow:0 8px 18px -8px rgba(239,68,68,.4);}   /* تمييز زرار الخطر عند الـ hover */
button.warn{background:#241d10;}   /* زرار التحذير (بني غامق) */
button.warn:hover{border-color:rgba(234,179,8,.5); box-shadow:0 8px 18px -8px rgba(234,179,8,.35);}   /* تمييز زرار التحذير عند الـ hover */
button.ghost{background:transparent;}   /* زرار شفاف بدون خلفية */
button.sm{flex:none; padding:8px 12px; font-size:12px;}   /* نسخة صغيرة من الزرار */
button.icon-only{flex:none; width:36px; height:36px; padding:0; border-radius:10px;}   /* زرار دايري صغير بأيقونة فقط */
.ripple{position:absolute; border-radius:50%; background:rgba(255,255,255,.45); transform:scale(0);   /* دايرة تأثير الضغطة */
  animation:rippleAnim .55s ease-out; pointer-events:none;}   /* تشغيل أنيميشن التوسع */
@keyframes rippleAnim{to{transform:scale(2.6); opacity:0;}}   /* توسع الدايرة وتلاشيها */

/* ---------- settings form ---------- */
/* حقول الإدخال في تاب Settings (الثريشهولدز) + شكل قراءة المعايرة (cal-readout) */
.field{margin-bottom:14px;}
.field label{display:block; color:var(--muted); font-size:11.5px; margin-bottom:5px; font-weight:600;}
.field input[type=number],.field input[type=text]{width:100%; background:var(--card-2); border:1px solid var(--border); color:var(--text);
  border-radius:10px; padding:11px; font-size:14px; font-weight:700; font-family:inherit;
  transition:border-color .25s var(--ease), box-shadow .25s var(--ease);}
.field input:focus{outline:none; border-color:var(--accent); box-shadow:0 0 0 3px rgba(255,138,30,.2);}
.field .hint{font-size:11px; color:var(--muted-2); margin-top:5px; line-height:1.5;}
.two-col{display:grid; grid-template-columns:1fr 1fr; gap:12px;}

.cal-readout{display:flex; justify-content:space-between; background:var(--card-2); border-radius:10px; padding:10px 12px;
  margin-bottom:10px; font-size:12.5px;}
.cal-readout .k{color:var(--muted);}
.cal-readout .v{font-weight:800; font-variant-numeric:tabular-nums;}
.cal-readout .v.bad{color:var(--red);}

footer{text-align:center; color:var(--muted-2); font-size:11px; margin-top:20px; letter-spacing:.3px;}

.toast{position:fixed; bottom:18px; left:50%; transform:translateX(-50%) translateY(20px); opacity:0;
  background:rgba(22,30,48,.94); backdrop-filter:blur(16px); color:#fff; padding:13px 20px; border-radius:14px;
  font-size:13.5px; z-index:120; border:1px solid var(--border-hi); box-shadow:0 12px 30px -8px rgba(0,0,0,.6);
  transition:opacity .35s var(--ease), transform .35s var(--ease); display:flex; align-items:center; gap:8px; max-width:88vw;}
.toast.show{opacity:1; transform:translateX(-50%) translateY(0);}
.toast.success{border-color:rgba(34,197,94,.6);}
.toast.warning{border-color:rgba(234,179,8,.6);}
.toast.danger{border-color:rgba(239,68,68,.6);}

/* ---------- project info tab ---------- */
/* تنسيق تاب "Project Info": جدول التوصيلات، قايمة القطع ووظيفتها، وخطوات تصعيد الإنذار */
.info-hero{text-align:center; margin-bottom:18px;}
.info-hero h2{font-size:20px; font-weight:800; margin:0;}
.info-hero p{font-size:12.5px; color:var(--muted); margin:6px 0 0;}
.spec-row{display:flex; justify-content:space-between; padding:9px 0; border-bottom:1px dashed var(--border); font-size:13px;}
.spec-row:last-child{border-bottom:none;}
.spec-row .k{color:var(--muted);}
.spec-row .v{font-weight:700; font-family:ui-monospace,Consolas,monospace;}
.schem-table{width:100%; border-collapse:collapse; font-size:12px;}
.schem-table th{text-align:left; color:var(--muted); font-weight:700; font-size:10px; text-transform:uppercase;
  letter-spacing:.4px; padding:6px 8px; border-bottom:1px solid var(--border);}
.schem-table td{padding:7px 8px; border-bottom:1px solid var(--border); color:var(--text); vertical-align:middle;}
.schem-table tr:last-child td{border-bottom:none;}
.schem-table td.pin{font-family:ui-monospace,Consolas,monospace; font-weight:700; color:var(--accent); white-space:nowrap;}
.comp-item{display:flex; gap:12px; padding:12px 0; border-bottom:1px solid var(--border);}
.comp-item:last-child{border-bottom:none;}
.comp-icon{width:38px;height:38px;border-radius:11px; background:linear-gradient(135deg,var(--accent),var(--accent-2));
  display:flex; align-items:center; justify-content:center; color:#1a1205; flex-shrink:0;
  box-shadow:0 4px 12px -2px rgba(255,138,30,.45);}
.comp-text .name{font-weight:700; font-size:13.5px; margin-bottom:2px;}
.comp-text .role{font-size:11px; color:var(--accent); font-weight:700; text-transform:uppercase; letter-spacing:.4px; margin-bottom:3px;}
.comp-text .desc{font-size:12px; color:var(--muted); line-height:1.5;}
.stage-item{display:flex; align-items:flex-start; gap:10px; padding:10px 0; border-bottom:1px solid var(--border);}
.stage-item:last-child{border-bottom:none;}
.stage-num{width:24px;height:24px;border-radius:50%; background:var(--card-2); border:1px solid var(--border);
  display:flex; align-items:center; justify-content:center; font-size:11px; font-weight:800; flex-shrink:0; margin-top:1px;}
.stage-item b{font-size:13px;}
.stage-item p{margin:2px 0 0; font-size:12px; color:var(--muted); line-height:1.5;}

/* ---------- employees tab ---------- */
/* شبكة كروت الموظفين -- كل كارت فيه أفاتار بأول حرفين من الاسم، الاسم، الوظيفة، وكود الفيست */
.emp-grid{display:grid; grid-template-columns:repeat(auto-fit,minmax(150px,1fr)); gap:10px;}
.emp-card{background:var(--card); border:1px solid var(--border); border-radius:16px; padding:14px; cursor:pointer;
  transition:transform .3s var(--ease), border-color .3s; backdrop-filter:blur(14px); text-align:left;}
.emp-card:hover{transform:translateY(-3px); border-color:var(--border-hi);}
.emp-avatar{width:40px;height:40px;border-radius:50%; background:linear-gradient(135deg,var(--blue),var(--blue-2));
  display:flex; align-items:center; justify-content:center; color:#fff; font-weight:800; font-size:15px; margin-bottom:10px;}
.emp-name{font-weight:700; font-size:13.5px; margin-bottom:2px; overflow:hidden; text-overflow:ellipsis; white-space:nowrap;}
.emp-role{font-size:11.5px; color:var(--muted); margin-bottom:8px; overflow:hidden; text-overflow:ellipsis; white-space:nowrap;}
.emp-vest{display:inline-flex; align-items:center; gap:5px; font-size:10.5px; color:var(--accent); font-weight:700;
  background:rgba(255,138,30,.12); padding:4px 8px; border-radius:999px;}
.empty-state{text-align:center; padding:30px 10px; color:var(--muted);}
.empty-state .ic{width:36px;height:36px; margin-bottom:10px; opacity:.5;}

/* ---------- modal ---------- */
/* شكل البوب أب (النافذة المنبثقة) العام -- مستخدم في الثلاث مودالز: إنذار، إضافة/تعديل
   موظف، وتفاصيل موظف. .show هي اللي بتظهر المودال فعلياً */
.modal-overlay{position:fixed; inset:0; background:rgba(5,7,12,.72); backdrop-filter:blur(6px); z-index:200;
  display:none; align-items:center; justify-content:center; padding:20px; opacity:0; transition:opacity .3s var(--ease);}
.modal-overlay.show{display:flex; opacity:1;}
.modal-box{background:var(--card-solid); border:1px solid var(--border-hi); border-radius:20px; padding:22px;
  max-width:420px; width:100%; max-height:86vh; overflow-y:auto; box-shadow:0 24px 60px -12px rgba(0,0,0,.7);
  transform:scale(.92) translateY(14px); transition:transform .35s var(--ease); position:relative;}
.modal-overlay.show .modal-box{transform:scale(1) translateY(0);}
.modal-box h3{margin:0 0 4px; font-size:16px; font-weight:800; display:flex; align-items:center; gap:9px;}
.modal-close{position:absolute; top:16px; right:16px; width:30px; height:30px; border-radius:50%; border:none;
  background:var(--card-2); color:var(--muted); display:flex; align-items:center; justify-content:center; cursor:pointer; flex:none; padding:0;}
.modal-close:hover{color:var(--text); border-color:var(--border-hi); transform:none;}
.reason-list{display:flex; flex-direction:column; gap:8px; margin:14px 0;}
.reason-item{display:flex; align-items:center; gap:10px; background:rgba(239,68,68,.12); border:1px solid rgba(239,68,68,.35);
  border-radius:12px; padding:10px 12px; font-size:13px; font-weight:700; color:#ffd7d7;}
.reason-item .ic{color:#ff8a8a; flex-shrink:0;}
.stage-pill{display:inline-flex; align-items:center; gap:6px; font-size:11px; font-weight:700; color:var(--muted);
  background:var(--card-2); padding:5px 10px; border-radius:999px; margin-bottom:8px;}

/* ---------- RTL / small screens ---------- */
/* تعديل بسيط للشاشات الصغيرة (موبايل) -- عمودين الإعدادات بيبقوا عمود واحد */
@media (max-width:420px){
  .two-col{grid-template-columns:1fr;}
}
</style>
</head>
<body>

<svg style="position:absolute;width:0;height:0;overflow:hidden" aria-hidden="true" focusable="false">
<defs>
<symbol id="ic-grid" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7"></rect><rect x="14" y="3" width="7" height="7"></rect><rect x="14" y="14" width="7" height="7"></rect><rect x="3" y="14" width="7" height="7"></rect></symbol>
<symbol id="ic-info" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"></circle><line x1="12" y1="16" x2="12" y2="12"></line><line x1="12" y1="8" x2="12.01" y2="8"></line></symbol>
<symbol id="ic-users" viewBox="0 0 24 24"><path d="M17 21v-2a4 4 0 0 0-4-4H5a4 4 0 0 0-4 4v2"></path><circle cx="9" cy="7" r="4"></circle><path d="M23 21v-2a4 4 0 0 0-3-3.87"></path><path d="M16 3.13a4 4 0 0 1 0 7.75"></path></symbol>
<symbol id="ic-sliders" viewBox="0 0 24 24"><line x1="4" y1="21" x2="4" y2="14"></line><line x1="4" y1="10" x2="4" y2="3"></line><line x1="12" y1="21" x2="12" y2="12"></line><line x1="12" y1="8" x2="12" y2="3"></line><line x1="20" y1="21" x2="20" y2="16"></line><line x1="20" y1="12" x2="20" y2="3"></line><line x1="1" y1="14" x2="7" y2="14"></line><line x1="9" y1="8" x2="15" y2="8"></line><line x1="17" y1="16" x2="23" y2="16"></line></symbol>
<symbol id="ic-thermometer" viewBox="0 0 24 24"><path d="M14 14.76V3.5a2.5 2.5 0 0 0-5 0v11.26a4.5 4.5 0 1 0 5 0z"></path></symbol>
<symbol id="ic-droplet" viewBox="0 0 24 24"><path d="M12 2s6 7 6 11.5a6 6 0 0 1-12 0C6 9 12 2 12 2z"></path></symbol>
<symbol id="ic-wind" viewBox="0 0 24 24"><path d="M9.59 4.59A2 2 0 1 1 11 8H2"></path><path d="M12.59 19.41A2 2 0 1 0 14 16H2"></path><path d="M17.73 7.73A2.5 2.5 0 1 1 19.5 12H2"></path></symbol>
<symbol id="ic-cloud" viewBox="0 0 24 24"><path d="M18 10h-1.26A8 8 0 1 0 9 20h9a5 5 0 0 0 0-10z"></path></symbol>
<symbol id="ic-flame" viewBox="0 0 24 24"><path d="M12 2c1 3-3 4-3 8a3 3 0 0 0 6 0c1-2-1-3-1-5 2 1 4 4 4 7a6 6 0 0 1-12 0c0-5 3-7 6-10z"></path></symbol>
<symbol id="ic-activity" viewBox="0 0 24 24"><polyline points="22 12 18 12 15 21 9 3 6 12 2 12"></polyline></symbol>
<symbol id="ic-bell" viewBox="0 0 24 24"><path d="M18 8a6 6 0 1 0-12 0c0 7-3 9-3 9h18s-3-2-3-9"></path><path d="M13.73 21a2 2 0 0 1-3.46 0"></path></symbol>
<symbol id="ic-zap" viewBox="0 0 24 24"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"></polygon></symbol>
<symbol id="ic-bulb" viewBox="0 0 24 24"><path d="M9 18h6"></path><path d="M10 22h4"></path><path d="M12 2a7 7 0 0 0-4 12.74V17h8v-2.26A7 7 0 0 0 12 2z"></path></symbol>
<symbol id="ic-volume" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"></polygon><path d="M19.07 4.93a10 10 0 0 1 0 14.14"></path><path d="M15.54 8.46a5 5 0 0 1 0 7.07"></path></symbol>
<symbol id="ic-fan" viewBox="0 0 24 24"><circle cx="12" cy="12" r="1.6"></circle><path d="M12 12c0-3.5-2-6-5-6s-2 4 1 5.2C5.5 12.5 3 13.5 3 16s4 2 5-1c.3-1 1-2 1.2-2.8"></path><path d="M12 12c3.5 0 6-2 6-5s-4-2-5.2 1C12.5 9.5 11.5 12 9 12"></path><path d="M12 12c0 3.5 2 6 5 6s2-4-1-5.2c-1.3-.3-2.3-1.3-3-2.8"></path></symbol>
<symbol id="ic-power" viewBox="0 0 24 24"><path d="M18.36 6.64a9 9 0 1 1-12.73 0"></path><line x1="12" y1="2" x2="12" y2="12"></line></symbol>
<symbol id="ic-user" viewBox="0 0 24 24"><path d="M20 21v-2a4 4 0 0 0-4-4H8a4 4 0 0 0-4 4v2"></path><circle cx="12" cy="7" r="4"></circle></symbol>
<symbol id="ic-user-plus" viewBox="0 0 24 24"><path d="M16 21v-2a4 4 0 0 0-4-4H5a4 4 0 0 0-4 4v2"></path><circle cx="8.5" cy="7" r="4"></circle><line x1="20" y1="8" x2="20" y2="14"></line><line x1="17" y1="11" x2="23" y2="11"></line></symbol>
<symbol id="ic-edit" viewBox="0 0 24 24"><path d="M11 4H4a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2v-7"></path><path d="M18.5 2.5a2.12 2.12 0 0 1 3 3L12 15l-4 1 1-4 9.5-9.5z"></path></symbol>
<symbol id="ic-trash" viewBox="0 0 24 24"><polyline points="3 6 5 6 21 6"></polyline><path d="M19 6l-1.5 14.5a2 2 0 0 1-2 1.8H8.5a2 2 0 0 1-2-1.8L5 6"></path><path d="M10 11v6"></path><path d="M14 11v6"></path><path d="M9 6V4a1 1 0 0 1 1-1h4a1 1 0 0 1 1 1v2"></path></symbol>
<symbol id="ic-x" viewBox="0 0 24 24"><line x1="18" y1="6" x2="6" y2="18"></line><line x1="6" y1="6" x2="18" y2="18"></line></symbol>
<symbol id="ic-clock" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"></circle><polyline points="12 7 12 12 16 14"></polyline></symbol>
<symbol id="ic-wifi" viewBox="0 0 24 24"><path d="M5 12.55a11 11 0 0 1 14.08 0"></path><path d="M1.42 9a16 16 0 0 1 21.16 0"></path><path d="M8.53 16.11a6 6 0 0 1 6.95 0"></path><line x1="12" y1="20" x2="12.01" y2="20"></line></symbol>
<symbol id="ic-shield" viewBox="0 0 24 24"><path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"></path></symbol>
<symbol id="ic-cpu" viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="2"></rect><rect x="9" y="9" width="6" height="6"></rect><line x1="9" y1="1" x2="9" y2="4"></line><line x1="15" y1="1" x2="15" y2="4"></line><line x1="9" y1="20" x2="9" y2="23"></line><line x1="15" y1="20" x2="15" y2="23"></line><line x1="20" y1="9" x2="23" y2="9"></line><line x1="20" y1="14" x2="23" y2="14"></line><line x1="1" y1="9" x2="4" y2="9"></line><line x1="1" y1="14" x2="4" y2="14"></line></symbol>
<symbol id="ic-check-circle" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"></circle><path d="M8 12.5l2.7 2.7L16 9.2"></path></symbol>
<symbol id="ic-alert-triangle" viewBox="0 0 24 24"><path d="M10.29 3.86L1.82 18a2 2 0 0 0 1.71 3h16.94a2 2 0 0 0 1.71-3L13.71 3.86a2 2 0 0 0-3.42 0z"></path><line x1="12" y1="9" x2="12" y2="13"></line><line x1="12" y1="17" x2="12.01" y2="17"></line></symbol>
<symbol id="ic-alert-octagon" viewBox="0 0 24 24"><polygon points="7.86 2 16.14 2 22 7.86 22 16.14 16.14 22 7.86 22 2 16.14 2 7.86 7.86 2"></polygon><line x1="12" y1="8" x2="12" y2="12"></line><line x1="12" y1="16" x2="12.01" y2="16"></line></symbol>
<symbol id="ic-save" viewBox="0 0 24 24"><path d="M19 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h11l5 5v11a2 2 0 0 1-2 2z"></path><polyline points="17 21 17 13 7 13 7 21"></polyline><polyline points="7 3 7 8 15 8"></polyline></symbol>
<symbol id="ic-target" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"></circle><circle cx="12" cy="12" r="5"></circle><circle cx="12" cy="12" r="1"></circle></symbol>
<symbol id="ic-list" viewBox="0 0 24 24"><line x1="8" y1="6" x2="21" y2="6"></line><line x1="8" y1="12" x2="21" y2="12"></line><line x1="8" y1="18" x2="21" y2="18"></line><line x1="3" y1="6" x2="3.01" y2="6"></line><line x1="3" y1="12" x2="3.01" y2="12"></line><line x1="3" y1="18" x2="3.01" y2="18"></line></symbol>
<symbol id="ic-arrow-left" viewBox="0 0 24 24"><line x1="19" y1="12" x2="5" y2="12"></line><polyline points="12 19 5 12 12 5"></polyline></symbol>
<symbol id="ic-badge" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="16" rx="2"></rect><circle cx="9" cy="10" r="2"></circle><line x1="7" y1="16" x2="11" y2="16"></line><line x1="14" y1="9" x2="18" y2="9"></line><line x1="14" y1="13" x2="18" y2="13"></line></symbol>
<symbol id="ic-tool" viewBox="0 0 24 24"><path d="M14.7 6.3a1 1 0 0 0 0 1.4l1.6 1.6a1 1 0 0 0 1.4 0l3.77-3.77a6 6 0 0 1-7.94 7.94l-6.91 6.91a2.12 2.12 0 0 1-3-3l6.91-6.91a6 6 0 0 1 7.94-7.94l-3.76 3.76z"></path></symbol>
<symbol id="ic-watch" viewBox="0 0 24 24"><circle cx="12" cy="12" r="7"></circle><polyline points="12 9 12 12 13.5 13.5"></polyline><path d="M16.51 17.35l.35 3.83a2 2 0 0 1-2 2.18h-5.72a2 2 0 0 1-2-2.18l.35-3.83"></path><path d="M7.49 6.65l-.35-3.83A2 2 0 0 1 9.14.64h5.72a2 2 0 0 1 2 2.18l-.35 3.83"></path></symbol>
<symbol id="ic-refresh" viewBox="0 0 24 24"><polyline points="23 4 23 10 17 10"></polyline><polyline points="1 20 1 14 7 14"></polyline><path d="M3.51 9a9 9 0 0 1 14.85-3.36L23 10M1 14l4.64 4.36A9 9 0 0 0 20.49 15"></path></symbol>
</defs>
</svg>

<div class="bg-blob b1"></div>
<div class="bg-blob b2"></div>
<div class="bg-blob b3"></div>

<div class="wrap">

  <header class="reveal d1">
    <div class="brand">
      <div class="vest-icon">
        <div class="body"></div>
        <div class="stripe s1"></div>
        <div class="stripe s2"></div>
        <div class="dot"></div>
      </div>
      <h1><span class="en">Smart Vest</span><span class="sub">Safety Dashboard</span></h1>
    </div>
    <div class="status-pill"><span id="connDot" class="dot-pulse"></span><span id="connText">Connecting&hellip;</span></div>
  </header>

  <div class="safety-bar reveal d1"></div>

  <nav class="tabs reveal d1">
    <button class="tab-btn active" data-tab="dash" onclick="showTab('dash')"><svg class="ic"><use href="#ic-grid"></use></svg>Dashboard</button>
    <button class="tab-btn" data-tab="emp" onclick="showTab('emp')"><svg class="ic"><use href="#ic-users"></use></svg>Employees</button>
    <button class="tab-btn" data-tab="settings" onclick="showTab('settings')"><svg class="ic"><use href="#ic-sliders"></use></svg>Settings</button>
    <button class="tab-btn" data-tab="info" onclick="showTab('info')"><svg class="ic"><use href="#ic-info"></use></svg>Project Info</button>
  </nav>

  <!-- ============================= DASHBOARD TAB ============================= -->
  <!-- تاب الداشبورد الرئيسي: البانر + كروت القراءات + التحكم في الكومبونتس + التحكم في الإنذار -->
  <div id="tabDash" class="tabpage active">

    <div id="banner" class="banner SAFE reveal d2">
      <span class="icon"><svg class="ic ic-lg"><use id="bannerIcon" href="#ic-shield"></use></svg></span>
      <span>
        <span id="bannerText">All Systems Normal</span>
        <small id="bannerSub">Worker is safe &middot; no active alerts</small>
      </span>
    </div>

    <button class="reopen-pill" id="reopenPill" onclick="openAlarmModal()">
      <svg class="ic"><use href="#ic-alert-octagon"></use></svg>
      Alarm still active &mdash; tap to view
    </button>

    <div class="grid reveal d3">
      <div class="stat" id="statTemp">
        <div class="label"><svg class="ic"><use href="#ic-thermometer"></use></svg>Temperature</div>
        <div class="value">&ndash;&ndash;&deg;C</div>
        <div class="sub neutral">&nbsp;</div>
      </div>
      <div class="stat" id="statHum">
        <div class="label"><svg class="ic"><use href="#ic-droplet"></use></svg>Humidity</div>
        <div class="value">&ndash;&ndash;%</div>
        <div class="sub neutral">&nbsp;</div>
      </div>
      <div class="stat" id="statAir">
        <div class="label"><svg class="ic"><use href="#ic-wind"></use></svg>Air Quality</div>
        <div class="value">&ndash;&ndash;</div>
        <div class="sub neutral">&nbsp;</div>
      </div>
      <div class="stat" id="statGas">
        <div class="label"><svg class="ic"><use href="#ic-cloud"></use></svg>Gas / Smoke Level</div>
        <div class="value">&ndash;&ndash;</div>
        <div class="sub neutral">&nbsp;</div>
      </div>
      <div class="stat" id="statFlame">
        <div class="label"><svg class="ic"><use href="#ic-flame"></use></svg>Fire Detection</div>
        <div class="value">&ndash;&ndash;</div>
        <div class="sub neutral">&nbsp;</div>
      </div>
      <div class="stat" id="statTilt">
        <div class="label"><svg class="ic"><use href="#ic-activity"></use></svg>Posture / Tilt</div>
        <div class="value">&ndash;&ndash;&deg;</div>
        <div class="sub neutral">&nbsp;</div>
      </div>
      <div class="stat" id="statButton">
        <div class="label"><svg class="ic"><use href="#ic-zap"></use></svg>Emergency Button</div>
        <div class="value">&ndash;&ndash;</div>
        <div class="sub neutral">&nbsp;</div>
      </div>
    </div>

    <div class="card reveal d4">
      <h2><span class="badge"><svg class="ic"><use href="#ic-power"></use></svg></span>Component Controls</h2>

      <div class="ctrl-block">
        <div class="row-label"><svg class="ic"><use href="#ic-bulb"></use></svg>Alarm LED</div>
        <div class="btns">
          <button class="sm" id="btnLedOn" onclick="sendControl('led_on')"><svg class="ic ic-sm"><use href="#ic-bulb"></use></svg>Turn On</button>
          <button class="sm" id="btnLedOff" onclick="sendControl('led_off')"><svg class="ic ic-sm"><use href="#ic-power"></use></svg>Turn Off</button>
        </div>
        <div class="ctrl-state" id="ledState">Status: &ndash;&ndash;</div>
      </div>

      <div class="ctrl-block">
        <div class="row-label"><svg class="ic"><use href="#ic-volume"></use></svg>Buzzer</div>
        <div class="btns">
          <button class="sm" id="btnBuzzTest" onclick="sendControl('buzzer_test')"><svg class="ic ic-sm"><use href="#ic-volume"></use></svg>Test Beep</button>
        </div>
        <div class="ctrl-state" id="buzzState">Status: &ndash;&ndash;</div>
      </div>

      <div class="ctrl-block">
        <div class="row-label"><svg class="ic"><use href="#ic-fan"></use></svg>Cooling Fan</div>
        <div class="segmented">
          <button id="fanAutoBtn" onclick="sendControl('fan_auto')"><svg class="ic ic-sm"><use href="#ic-refresh"></use></svg>Auto</button>
          <button id="fanOnBtn" onclick="sendControl('fan_on')">On</button>
          <button id="fanOffBtn" onclick="sendControl('fan_off')">Off</button>
        </div>
        <div class="ctrl-state" id="fanState">Status: &ndash;&ndash;</div>
      </div>
    </div>

    <div class="card reveal d5">
      <h2><span class="badge"><svg class="ic"><use href="#ic-bell"></use></svg></span>Alarm Controls</h2>
      <div class="btns">
        <button class="warn" onclick="sendControl('test_alarm')"><svg class="ic ic-sm"><use href="#ic-target"></use></svg>Test Alarm</button>
        <button class="danger" onclick="confirmStopAlarm()"><svg class="ic ic-sm"><use href="#ic-x"></use></svg>Stop Alarm</button>
      </div>
      <div class="field hint" style="margin-top:10px;">Stop Alarm is the same as holding the physical emergency button for 5 seconds &mdash; it works from anywhere in the building.</div>
    </div>

  </div>

  <!-- ============================= PROJECT INFO TAB ============================= -->
  <!-- تاب معلومات المشروع: شبكة/هاردوير، جدول التوصيلات، القطع ووظيفتها، مراحل تصعيد الإنذار -->
  <div id="tabInfo" class="tabpage">

    <div class="info-hero reveal d2">
      <h2>Smart Vest</h2>
      <p>An ESP32-powered wearable safety vest for industrial &amp; field workers &mdash; continuous environmental and fall monitoring with an on-board, self-hosted control panel.</p>
    </div>

    <div class="card reveal d3">
      <h2><span class="badge"><svg class="ic"><use href="#ic-wifi"></use></svg></span>Network &amp; Hardware</h2>
      <div class="spec-row"><span class="k">Network name (SSID)</span><span class="v">Smart Vest</span></div>
      <div class="spec-row"><span class="k">Password</span><span class="v">Astro123</span></div>
      <div class="spec-row"><span class="k">Dashboard address</span><span class="v">192.168.4.1</span></div>
      <div class="spec-row"><span class="k">Microcontroller</span><span class="v">ESP32</span></div>
      <div class="spec-row"><span class="k">Connection type</span><span class="v">Wi-Fi Access Point</span></div>
    </div>

    <div class="card reveal d4">
      <h2><span class="badge"><svg class="ic"><use href="#ic-cpu"></use></svg></span>Wiring</h2>
      <table class="schem-table">
        <tr><th>Component</th><th>Pin</th><th>Purpose</th></tr>
        <tr><td>DHT11</td><td class="pin">D4</td><td>Temperature &amp; humidity</td></tr>
        <tr><td>Emergency button</td><td class="pin">D25</td><td>Manual alarm trigger / stop</td></tr>
        <tr><td>MQ-135</td><td class="pin">D34</td><td>Air quality / toxic gas</td></tr>
        <tr><td>Buzzer</td><td class="pin">D33</td><td>Alarm sound</td></tr>
        <tr><td>MQ-2</td><td class="pin">D35</td><td>Combustible gas / smoke</td></tr>
        <tr><td>Flame sensor</td><td class="pin">D32</td><td>Fire detection</td></tr>
        <tr><td>LED</td><td class="pin">D26</td><td>Alarm indicator (with buzzer)</td></tr>
        <tr><td>Relay</td><td class="pin">D23</td><td>Cooling fan switching</td></tr>
        <tr><td>MPU6050</td><td class="pin">D21 / D22</td><td>Fall &amp; tilt detection (I&sup2;C)</td></tr>
      </table>
    </div>

    <div class="card reveal d5">
      <h2><span class="badge"><svg class="ic"><use href="#ic-list"></use></svg></span>Components &amp; What They Do</h2>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-thermometer"></use></svg></div>
        <div class="comp-text"><div class="name">DHT11</div><div class="role">Climate Sensor</div><div class="desc">Measures the ambient temperature and humidity around the worker; drives the automatic cooling fan.</div></div>
      </div>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-wind"></use></svg></div>
        <div class="comp-text"><div class="name">MQ-135</div><div class="role">Air Quality Sensor</div><div class="desc">Detects poor air quality and toxic/harmful gases in the worker's surroundings.</div></div>
      </div>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-cloud"></use></svg></div>
        <div class="comp-text"><div class="name">MQ-2</div><div class="role">Gas &amp; Smoke Sensor</div><div class="desc">Detects combustible gas, LPG and smoke &mdash; an early warning for fire or a gas leak.</div></div>
      </div>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-flame"></use></svg></div>
        <div class="comp-text"><div class="name">Flame Sensor</div><div class="role">Fire Detector</div><div class="desc">Watches directly for open flame / infrared fire signature nearby.</div></div>
      </div>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-activity"></use></svg></div>
        <div class="comp-text"><div class="name">MPU6050</div><div class="role">Motion Sensor</div><div class="desc">6-axis accelerometer/gyroscope used to detect a fall or dangerous tilt, relative to a calibrated "normal" position.</div></div>
      </div>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-zap"></use></svg></div>
        <div class="comp-text"><div class="name">Push Button</div><div class="role">Manual Emergency Trigger</div><div class="desc">Lets the worker sound the alarm themselves, and is also the universal "stop" switch (hold 5 seconds).</div></div>
      </div>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-bell"></use></svg></div>
        <div class="comp-text"><div class="name">Buzzer &amp; LED</div><div class="role">Alarm Output</div><div class="desc">Sound and light alert that escalates the longer a danger goes unacknowledged.</div></div>
      </div>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-fan"></use></svg></div>
        <div class="comp-text"><div class="name">Relay &amp; Fan</div><div class="role">Active Cooling</div><div class="desc">Switches a cooling fan on automatically once the worker gets too hot, or on command from the dashboard.</div></div>
      </div>
      <div class="comp-item">
        <div class="comp-icon"><svg class="ic"><use href="#ic-cpu"></use></svg></div>
        <div class="comp-text"><div class="name">ESP32</div><div class="role">Controller &amp; Web Server</div><div class="desc">Reads every sensor, runs the alarm logic, and hosts this entire dashboard over its own Wi-Fi network.</div></div>
      </div>
    </div>

    <div class="card reveal d6">
      <h2><span class="badge"><svg class="ic"><use href="#ic-bell"></use></svg></span>How the Alarm Escalates</h2>
      <div class="stage-item"><div class="stage-num">1</div><div><b>0&ndash;5 seconds</b><p>Slow, spaced-out beeps &mdash; a gentle first warning.</p></div></div>
      <div class="stage-item"><div class="stage-num">2</div><div><b>5&ndash;10 seconds</b><p>Beeping speeds up if nothing has been acknowledged.</p></div></div>
      <div class="stage-item"><div class="stage-num">3</div><div><b>10 seconds+</b><p>Fastest, most urgent pattern &mdash; continues until it is stopped.</p></div></div>
      <div class="stage-item"><div class="stage-num"><svg class="ic ic-sm"><use href="#ic-x"></use></svg></div><div><b>Stopping it</b><p>Hold the physical emergency button for 5 full seconds, or use "Stop Alarm" on the Dashboard tab. Closing a pop-up only hides it &mdash; the alarm keeps running. "Snooze" pauses it for 1 minute and brings it back if the danger hasn't actually cleared.</p></div></div>
    </div>

  </div>

  <!-- ============================= EMPLOYEES TAB ============================= -->
  <!-- تاب الموظفين: زرار إضافة موظف + شبكة الكروت (بتتبني بجافاسكريبت loadEmployees()) -->
  <div id="tabEmp" class="tabpage">
    <div class="card reveal d2">
      <h2><span class="badge"><svg class="ic"><use href="#ic-users"></use></svg></span>Vest Wearers</h2>
      <div class="btns" style="margin-bottom:14px;">
        <button class="primary" onclick="openEmployeeForm(null)"><svg class="ic ic-sm"><use href="#ic-user-plus"></use></svg>Add Employee</button>
      </div>
      <div class="emp-grid" id="empGrid"></div>
    </div>
  </div>

  <!-- ============================= SETTINGS TAB ============================= -->
  <!-- تاب الإعدادات: الثريشهولدز القابلة للتعديل + معايرة الميلان + معلومات الشبكة -->
  <div id="tabSettings" class="tabpage">

    <div class="card reveal d2">
      <h2><span class="badge"><svg class="ic"><use href="#ic-sliders"></use></svg></span>Alarm Thresholds</h2>
      <div class="two-col">
        <div class="field">
          <label>High Temperature Alarm (&deg;C)</label>
          <input type="number" step="0.5" id="cfgTemp">
        </div>
        <div class="field">
          <label>Fan Auto-On Temperature (&deg;C)</label>
          <input type="number" step="0.5" id="cfgFanTemp">
        </div>
        <div class="field">
          <label>Combustible Gas / Smoke (MQ-2)</label>
          <input type="number" step="1" id="cfgMq2">
        </div>
        <div class="field">
          <label>Air Quality / Toxic Gas (MQ-135)</label>
          <input type="number" step="1" id="cfgMq135">
        </div>
        <div class="field">
          <label>Tilt / Fall Threshold (&deg;)</label>
          <input type="number" step="1" id="cfgTilt">
        </div>
      </div>
      <div class="field hint">Gas thresholds are raw sensor readings (0&ndash;4095). Lower the number to make a sensor more sensitive.</div>
      <div class="btns">
        <button class="primary" onclick="saveSettings()"><svg class="ic ic-sm"><use href="#ic-save"></use></svg>Save Settings</button>
      </div>
    </div>

    <div class="card reveal d3">
      <h2><span class="badge"><svg class="ic"><use href="#ic-target"></use></svg></span>Tilt Calibration</h2>
      <div class="cal-readout"><span class="k">Current deviation from "normal"</span><span class="v" id="calDeviation">&ndash;&ndash;&deg;</span></div>
      <div class="field hint">Have the worker stand/sit in their normal working position, then press Calibrate &mdash; that position becomes the new baseline for fall/tilt detection.</div>
      <div class="btns">
        <button class="primary" onclick="calibrateTilt()"><svg class="ic ic-sm"><use href="#ic-target"></use></svg>Calibrate Now</button>
      </div>
    </div>

    <div class="card reveal d4">
      <h2><span class="badge"><svg class="ic"><use href="#ic-wifi"></use></svg></span>Network Info</h2>
      <div class="spec-row"><span class="k">SSID</span><span class="v">Smart Vest</span></div>
      <div class="spec-row"><span class="k">Password</span><span class="v">Astro123</span></div>
      <div class="spec-row"><span class="k">Dashboard IP</span><span class="v">192.168.4.1</span></div>
      <div class="spec-row"><span class="k">Device uptime</span><span class="v" id="uptimeVal">&ndash;&ndash;</span></div>
    </div>

  </div>

  <footer>ASTRO.2026</footer>
</div>

<!-- ============================= ALARM MODAL ============================= -->
<!-- بوب أب الإنذار: بتظهر تلقائي لما يكون فيه إنذار شغال، فيها سبب/أسباب الإنذار،
     وزراري Snooze (تأجيل دقيقة) و Close (× بتقفل البوب أب بس من غير ما توقف الإنذار) -->
<div class="modal-overlay" id="alarmModal">
  <div class="modal-box">
    <button class="modal-close" onclick="dismissAlarmModal()"><svg class="ic ic-sm"><use href="#ic-x"></use></svg></button>
    <h3><svg class="ic ic-lg" style="color:var(--red)"><use href="#ic-alert-octagon"></use></svg>Alarm Active</h3>
    <div class="stage-pill" id="alarmStagePill">Stage 1</div>
    <div class="reason-list" id="alarmReasonList"></div>
    <div class="btns">
      <button class="warn" onclick="snoozeAlarm()"><svg class="ic ic-sm"><use href="#ic-clock"></use></svg>Snooze 1 min</button>
      <button class="ghost" onclick="dismissAlarmModal()"><svg class="ic ic-sm"><use href="#ic-x"></use></svg>Close</button>
    </div>
  </div>
</div>

<!-- ============================= EMPLOYEE FORM MODAL ============================= -->
<!-- بوب أب إضافة/تعديل موظف -- نفس الفورم بيستخدم للحالتين (editingEmployeeId بيحدد لو تعديل) -->
<div class="modal-overlay" id="empFormModal">
  <div class="modal-box">
    <button class="modal-close" onclick="closeEmployeeForm()"><svg class="ic ic-sm"><use href="#ic-x"></use></svg></button>
    <h3 id="empFormTitle"><svg class="ic ic-lg"><use href="#ic-user-plus"></use></svg>Add Employee</h3>
    <div class="field"><label>Full Name</label><input type="text" id="empName" placeholder="e.g. Ahmed Samir"></div>
    <div class="field"><label>Position / Role</label><input type="text" id="empPosition" placeholder="e.g. Site Technician"></div>
    <div class="field"><label>Vest ID</label><input type="text" id="empVestId" value="VEST-01"></div>
    <div class="btns">
      <button class="primary" onclick="submitEmployeeForm()"><svg class="ic ic-sm"><use href="#ic-save"></use></svg>Save</button>
    </div>
  </div>
</div>

<!-- ============================= EMPLOYEE DETAIL MODAL ============================= -->
<!-- بوب أب تفاصيل الموظف -- بيظهر قراءات الفيست الخاصة بيه + زراري تعديل وحذف -->
<div class="modal-overlay" id="empDetailModal">
  <div class="modal-box">
    <button class="modal-close" onclick="closeEmployeeDetail()"><svg class="ic ic-sm"><use href="#ic-x"></use></svg></button>
    <h3><svg class="ic ic-lg"><use href="#ic-badge"></use></svg><span id="detName">&ndash;</span></h3>
    <div class="field hint" id="detRole" style="margin-top:-6px;">&ndash;</div>
    <div class="grid" id="detReadings" style="margin-top:14px;"></div>
    <div class="btns" style="margin-top:4px;">
      <button class="sm" id="detEditBtn"><svg class="ic ic-sm"><use href="#ic-edit"></use></svg>Edit</button>
      <button class="sm danger" id="detDeleteBtn"><svg class="ic ic-sm"><use href="#ic-trash"></use></svg>Delete</button>
    </div>
  </div>
</div>

<div class="toast" id="toast"></div>

<script>
// =====================================================================================
// Smart Vest dashboard client
// Polls the ESP32 every second for live sensor + alarm state, and talks to it through
// a small JSON API (/api/status, /api/control, /api/settings, /api/employees).
//
// ملخص جزء الجافاسكريبت: دا "عقل" الصفحة في المتصفح -- بيسأل الجهاز كل ثانية عن
// آخر حالة (/api/status) ويحدّث كل شيء على الشاشة، وبيبعت أوامر التحكم (/api/control)
// لما تدوس على أي زرار، وبيدير تابات الموظفين والإعدادات كمان.
// =====================================================================================
// cfg: نسخة محلية من الإعدادات (الثريشهولدز) -- بتُحدّث من loadSettingsForm()، وبتُستخدم
// في renderStatus() عشان نقرر لو قراءة سينسور معينة "عالية" (bad) أو "طبيعية" (ok)
let cfg = { tempAlarmC:45, fanAutoTempC:30, mq2Threshold:1800, mq135Threshold:1500, tiltThresholdDeg:35 };
let lastStatus = null;   // آخر رد استلمناه من /api/status (بنستخدمه برا الدالة اللي استقبلته)
let alarmModalDismissedFor = null; // بتفتكر "جلسة الإنذار" اللي المستخدم قفلها قبل كده (بالـ alarmStartedAt) عشان البوب أب ما يفتحش تاني لنفس الإنذار
let empCache = [];          // نسخة محلية من قايمة الموظفين (بعد آخر تحميل من السيرفر)
let editingEmployeeId = null; // الـ ID بتاع الموظف اللي بيتعدّل دلوقتي (null = إحنا بنضيف موظف جديد)

// اختصار صغير بديل عن document.getElementById المطولة
function qs(id){ return document.getElementById(id); }

// ---------------------------- tabs ----------------------------
// بتتنادى لما تدوس على أي زرار تاب -- بتخفي كل التابات وتظهر بس التاب المطلوب،
// وبتحمّل بيانات جديدة لو التاب هو الموظفين أو الإعدادات
function showTab(name){
  document.querySelectorAll('.tabpage').forEach(function(p){ p.classList.remove('active'); });   // إخفاء كل صفحات التابات (نشيل كلاس active من كل واحدة)
  document.querySelectorAll('.tab-btn').forEach(function(b){ b.classList.remove('active'); });    // إلغاء تفعيل كل أزرار التابات
  qs('tab' + name.charAt(0).toUpperCase() + name.slice(1)).classList.add('active');   // إظهار صفحة التاب المطلوب (مثلاً "dash" -> "tabDash")
  document.querySelector('.tab-btn[data-tab="' + name + '"]').classList.add('active');   // تفعيل الزرار المطابق لهذا التاب
  if (name === 'emp') loadEmployees();        // لو التاب هو الموظفين، نحمّل قايمة الموظفين الطازة
  if (name === 'settings') loadSettingsForm();   // لو التاب هو الإعدادات، نحمّل الإعدادات الطازة
}

// ---------------------------- button ripple ----------------------------
// تأثير بصري بس: كل مرة تدوس على أي زرار، بيتولد دايرة صغيرة بيضاء شفافة في مكان
// الدوسة وتتوسع وتختفي (ripple) -- زي تأثير أندرويد Material Design
document.addEventListener('click', function(e){
  const btn = e.target.closest('button');   // نلاقي أقرب عنصر <button> للدوسة (لو اتدوس جوه أيقونة مثلاً)
  if (!btn) return;                           // الدوسة مكانتش على زرار -- مفيش حاجة نعملها
  const r = btn.getBoundingClientRect();      // أبعاد ومكان الزرار على الشاشة
  const ripple = document.createElement('span');   // إنشاء عنصر span جديد للتأثير
  ripple.className = 'ripple';                 // إعطاؤه كلاس الـ ripple (الشكل والأنيميشن في CSS)
  const size = Math.max(r.width, r.height);    // حجم الدايرة = أكبر بعد في الزرار (عشان تغطيه بالكامل)
  ripple.style.width = ripple.style.height = size + 'px';   // ضبط عرض وارتفاع الدايرة
  ripple.style.left = (e.clientX - r.left - size/2) + 'px';   // وضع الدايرة أفقياً عند نقطة الدوسة بالظبط
  ripple.style.top = (e.clientY - r.top - size/2) + 'px';     // وضع الدايرة رأسياً عند نقطة الدوسة بالظبط
  btn.appendChild(ripple);                      // إضافة الدايرة داخل الزرار (الأنيميشن بيبدأ تلقائي من CSS)
  setTimeout(function(){ ripple.remove(); }, 600);   // حذف الدايرة بعد 600 ملي ثانية (لما الأنيميشن يخلص)
});

// ---------------------------- toast ----------------------------
// رسالة صغيرة تظهر تحت الشاشة لمدة قصيرة (نجاح/تحذير/خطر) وبعدين تختفي أوتوماتيك
let toastTimer = null;   // معرّف المؤقّت الحالي (عشان نقدر نلغيه لو ظهرت رسالة جديدة قبل ما القديمة تختفي)
function toast(msg, type){
  const t = qs('toast');                          // عنصر الـ toast الثابت في الصفحة
  t.textContent = msg;                              // وضع نص الرسالة
  t.className = 'toast show ' + (type || '');       // إظهاره + تلوينه حسب النوع (success/warning/danger)
  clearTimeout(toastTimer);                          // إلغاء أي مؤقّت إخفاء قديم لسه شغال
  toastTimer = setTimeout(function(){ t.className = 'toast'; }, 2600);   // إخفاء الرسالة تلقائياً بعد 2.6 ثانية
}

// ---------------------------- status polling ----------------------------
// بتحول كود السبب المختصر (الجاي من ESP32) لنص واضح يظهر للمستخدم، وأيقونة مناسبة
const REASON_LABELS = {   // قاموس: كود السبب (من ESP32) -> النص الكامل اللي يظهر للمستخدم
  FALL: 'Fall / Dangerous Tilt Detected',       // سقوط / ميلان خطر
  TEMP: 'High Temperature',                      // حرارة عالية
  MQ2: 'Combustible Gas / Smoke Detected',       // غاز قابل للاشتعال / دخان
  MQ135: 'Poor Air Quality / Toxic Gas',         // جودة هواء وحشة / غاز سام
  FLAME: 'Fire Detected',                         // حريقة
  MANUAL: 'Emergency Button Pressed',             // الزرار اليدوي
  TEST: 'Test Alarm (Admin)'                      // إنذار تجريبي
};
const REASON_ICONS = {   // قاموس: كود السبب -> اسم الأيقونة (SVG symbol id) المناسبة له
  FALL:'ic-activity', TEMP:'ic-thermometer', MQ2:'ic-cloud', MQ135:'ic-wind',
  FLAME:'ic-flame', MANUAL:'ic-zap', TEST:'ic-target'
};

// بتحول عدد الملي ثانية (uptime الجهاز) لنص مقروء زي "2h 5m 30s"
function fmtUptime(ms){
  let s = Math.floor(ms/1000);                 // تحويل من ملي ثانية لثواني كاملة
  const h = Math.floor(s/3600); s -= h*3600;    // استخراج عدد الساعات، وطرحها من الثواني المتبقية
  const m = Math.floor(s/60); s -= m*60;        // استخراج عدد الدقايق، وطرحها من الثواني المتبقية
  return (h?h+'h ':'') + m + 'm ' + s + 's';    // تجميع النص النهائي (الساعات تظهر بس لو أكتر من صفر)
}

// بتحدّث كارت سينسور واحد في الداشبورد: القيمة الرئيسية + سطر الحالة (ok/bad/neutral)
function setStat(el, valueHtml, subText, subClass){
  el.querySelector('.value').innerHTML = valueHtml;     // كتابة القيمة الرئيسية (مثلاً "25.0°C")
  const sub = el.querySelector('.sub');                   // عنصر سطر الحالة الصغير تحت القيمة
  sub.textContent = subText;                               // كتابة نص الحالة (مثلاً "Normal"/"High")
  sub.className = 'sub ' + subClass;                       // تلوين سطر الحالة حسب الكلاس (ok/bad/neutral)
  el.classList.remove('ok','bad');                          // إزالة أي تلوين قديم على شريط الكارت نفسه
  if (subClass === 'bad') el.classList.add('bad');          // تلوين شريط الكارت أحمر لو الحالة خطر
  else if (subClass === 'ok') el.classList.add('ok');       // تلوين شريط الكارت أخضر لو الحالة طبيعية
}

// الدالة الرئيسية اللي بتاخد رد /api/status وتحدّث كل حاجة في الصفحة بيها: كروت
// السينسورز، حالة الكومبونتس، البانر، وفتح/قفل بوب أب الإنذار. بتتنادى كل ثانية.
function renderStatus(s){
  lastStatus = s;                               // حفظ آخر حالة مستقبلة عشان نستخدمها برا الدالة دي
  qs('connDot').classList.remove('off');         // النقطة بتبقى خضرا (متصل) لأننا استقبلنا رد بنجاح
  qs('connText').textContent = 'Connected';       // كتابة "Connected" بجانب النقطة

  setStat(qs('statTemp'), (s.temp==null?'&ndash;&ndash;':s.temp.toFixed(1)) + '&deg;C',   // كارت الحرارة: القيمة أو "--" لو مفيش قراءة
    s.temp==null ? 'No reading' : (s.temp >= cfg.tempAlarmC ? 'High' : 'Normal'),            // نص الحالة: عالية لو تجاوزت الثريشهولد
    s.temp==null ? 'neutral' : (s.temp >= cfg.tempAlarmC ? 'bad' : 'ok'));                    // تلوين الكارت: أحمر لو عالية

  setStat(qs('statHum'), (s.humidity==null?'&ndash;&ndash;':Math.round(s.humidity)) + '%', 'Informational', 'neutral');   // كارت الرطوبة: معلوماتي بس (مفيش ثريشهولد ليها)

  setStat(qs('statAir'), s.mq135, s.mq135 >= cfg.mq135Threshold ? 'Elevated' : 'Normal',   // كارت جودة الهواء (MQ-135)
    s.mq135 >= cfg.mq135Threshold ? 'bad' : 'ok');                                            // أحمر لو تجاوزت الثريشهولد

  setStat(qs('statGas'), s.mq2, s.mq2 >= cfg.mq2Threshold ? 'Elevated' : 'Normal',   // كارت الغاز/الدخان (MQ-2)
    s.mq2 >= cfg.mq2Threshold ? 'bad' : 'ok');                                         // أحمر لو تجاوزت الثريشهولد

  setStat(qs('statFlame'), s.flame ? 'FIRE' : 'Clear', s.flame ? 'Fire detected' : 'No flame seen',   // كارت الحريقة
    s.flame ? 'bad' : 'ok');                                                                            // أحمر لو في حريقة

  setStat(qs('statTilt'), s.tiltDeviation.toFixed(1) + '&deg;', s.fallDetected ? 'Fall / tilt alert' : 'Stable',   // كارت الميلان/السقوط
    s.fallDetected ? 'bad' : 'ok');                                                                                   // أحمر لو في سقوط

  setStat(qs('statButton'), s.buttonPressed ? 'Pressed' : 'Idle', s.buttonPressed ? 'Held down' : 'Ready',   // كارت حالة الزرار
    s.buttonPressed ? 'bad' : 'neutral');                                                                        // أحمر لو مضغوط دلوقتي

  // component controls
  qs('ledState').innerHTML = 'Status: <b>' + (s.ledOn ? 'ON' : 'OFF') + '</b>' + (s.alarmActive ? ' (controlled by alarm)' : '');   // كتابة حالة الليد
  qs('btnLedOn').disabled = s.alarmActive;    // تعطيل زرار "تشغيل الليد" طول ما الإنذار شغال
  qs('btnLedOff').disabled = s.alarmActive;   // تعطيل زرار "تقفيل الليد" طول ما الإنذار شغال

  qs('buzzState').innerHTML = 'Status: <b>' + (s.buzzerOn ? 'SOUNDING' : 'Silent') + '</b>' + (s.alarmActive ? ' (controlled by alarm)' : '');   // كتابة حالة البازر
  qs('btnBuzzTest').disabled = s.alarmActive;   // تعطيل زرار "تجربة البازر" طول ما الإنذار شغال

  ['fanAutoBtn','fanOnBtn','fanOffBtn'].forEach(function(id){ qs(id).classList.remove('active'); });   // إلغاء تفعيل كل أزرار وضع المروحة
  if (s.fanMode === 'AUTO') qs('fanAutoBtn').classList.add('active');          // تفعيل زرار "Auto" لو هو الوضع الحالي
  if (s.fanMode === 'MANUAL_ON') qs('fanOnBtn').classList.add('active');       // تفعيل زرار "On" لو هو الوضع الحالي
  if (s.fanMode === 'MANUAL_OFF') qs('fanOffBtn').classList.add('active');     // تفعيل زرار "Off" لو هو الوضع الحالي
  qs('fanState').innerHTML = 'Status: <b>' + (s.fanRunning ? 'Running' : 'Stopped') + '</b> &middot; Mode: <b>' + s.fanMode.replace('_',' ') + '</b>';   // كتابة حالة المروحة الكاملة

  qs('uptimeVal').textContent = fmtUptime(s.uptime);                           // تحديث مدة تشغيل الجهاز في تاب الإعدادات
  qs('calDeviation').textContent = s.tiltDeviation.toFixed(1) + '°';            // تحديث قراءة انحراف الميلان في تاب الإعدادات
  qs('calDeviation').className = 'v' + (s.fallDetected ? ' bad' : '');          // تلوينها أحمر لو في سقوط حالياً

  // banner + modal
  const banner = qs('banner');   // عنصر البانر العريض فوق الداشبورد
  if (s.alarmActive && !s.alarmSnoozed){   // الإنذار شغال فعلياً (مش متأجل)
    banner.className = 'banner ALARM';                              // تلوين البانر أحمر مع رعشة
    qs('bannerIcon').setAttribute('href', '#ic-alert-octagon');      // تغيير الأيقونة لأيقونة التحذير
    qs('bannerText').textContent = 'ALARM ACTIVE';                   // النص الرئيسي
    qs('bannerSub').textContent = s.alarmReasons.map(function(r){ return REASON_LABELS[r] || r; }).join(' &middot; ');   // عرض كل الأسباب مفصولة بنقطة
  } else if (s.alarmActive && s.alarmSnoozed){   // الإنذار شغال بس متأجل (Snoozed)
    banner.className = 'banner SNOOZED';                              // تلوين البانر أصفر
    qs('bannerIcon').setAttribute('href', '#ic-clock');                 // أيقونة الساعة
    qs('bannerText').textContent = 'Alarm Snoozed';                     // النص الرئيسي
    qs('bannerSub').textContent = 'Will resume if the condition is still present';   // توضيح إنه هيرجع لو السبب لسه موجود
  } else {   // مفيش إنذار شغال -- كل شيء طبيعي
    banner.className = 'banner SAFE';                     // تلوين البانر أخضر
    qs('bannerIcon').setAttribute('href', '#ic-shield');    // أيقونة الدرع
    qs('bannerText').textContent = 'All Systems Normal';    // النص الرئيسي
    qs('bannerSub').textContent = 'Worker is safe · no active alerts';   // نص توضيحي
  }

  if (s.alarmActive){   // الإنذار شغال -- نحدّث بوب أب الإنذار
    renderAlarmModalContents(s);                     // تعبية محتوى البوب أب (المرحلة + الأسباب)
    const sessionKey = String(s.alarmStartedAt);       // معرّف ثابت لهذا الإنذار بالذات
    if (alarmModalDismissedFor !== sessionKey){        // المستخدم لسه ماقفلش البوب أب بتاع الإنذار دا
      qs('alarmModal').classList.add('show');            // إظهار البوب أب تلقائياً
      qs('reopenPill').classList.remove('show');          // إخفاء زرار "إعادة الفتح" (مش محتاجينه، البوب أب أصلاً مفتوح)
    } else {   // المستخدم قفل البوب أب بتاع الإنذار دا قبل كده
      qs('reopenPill').classList.toggle('show', !qs('alarmModal').classList.contains('show'));   // إظهار زرار "إعادة الفتح" لو البوب أب مقفول
    }
  } else {   // مفيش إنذار شغال دلوقتي
    qs('alarmModal').classList.remove('show');    // قفل البوب أب لو كان مفتوح
    qs('reopenPill').classList.remove('show');     // إخفاء زرار "إعادة الفتح"
    alarmModalDismissedFor = null;                  // تصفير ذاكرة "الإنذار المقفول" استعداداً للإنذار الجاي
  }
}

// بتعبّي محتوى بوب أب الإنذار (المرحلة الحالية + قايمة الأسباب) -- بتتنادى من renderStatus()
function renderAlarmModalContents(s){
  qs('alarmStagePill').textContent = s.alarmSnoozed ? 'Snoozed' : ('Stage ' + s.alarmStage);   // كتابة "Snoozed" أو "Stage N"
  const list = qs('alarmReasonList');   // الحاوية اللي هنضيف فيها كروت الأسباب
  list.innerHTML = '';                    // تفضية القايمة القديمة قبل إضافة الجديدة
  s.alarmReasons.forEach(function(r){     // المرور على كل سبب شغال دلوقتي
    const div = document.createElement('div');   // إنشاء عنصر جديد لهذا السبب
    div.className = 'reason-item';                 // إعطاؤه الكلاس المناسب (شكل أحمر)
    div.innerHTML = '<svg class="ic"><use href="#' + (REASON_ICONS[r]||'ic-alert-triangle') + '"></use></svg>' + (REASON_LABELS[r]||r);   // أيقونة + نص السبب
    list.appendChild(div);   // إضافته لقايمة الأسباب في البوب أب
  });
}

// بتفتح بوب أب الإنذار يدوي (لما تدوس على reopen-pill بعد ما تكون قفلته)
function openAlarmModal(){
  qs('alarmModal').classList.add('show');       // إظهار بوب أب الإنذار
  qs('reopenPill').classList.remove('show');     // إخفاء زرار "إعادة الفتح" (مش محتاجينه دلوقتي)
}
// بتقفل بوب أب الإنذار (زرار × أو Close) -- بتسجل إن المستخدم شاف الإنذار دا بالذات
// (بالـ alarmStartedAt) عشان ما يرجعش يفتح تلقائي لنفس الإنذار، وبتظهر الـ reopen-pill
// كتذكير إن الإنذار لسه شغال فعلياً (القفل دا بس بصري، الإنذار الحقيقي فاضل شغال)
function dismissAlarmModal(){
  qs('alarmModal').classList.remove('show');   // إخفاء البوب أب (بصري بس، الإنذار الحقيقي فاضل شغال)
  if (lastStatus && lastStatus.alarmActive){     // لو فيه إنذار شغال فعلياً دلوقتي
    alarmModalDismissedFor = String(lastStatus.alarmStartedAt);   // تسجيل إن المستخدم شاف هذا الإنذار بالذات
    qs('reopenPill').classList.add('show');                        // إظهار زرار "لسه شغال -- اضغط للعرض" كتذكير
  }
}

// بتطلب /api/status من الجهاز وتعرض النتيجة -- بتتنادى كل ثانية (setInterval تحت)
function fetchStatus(){
  fetch('/api/status').then(function(r){ return r.json(); }).then(function(s){   // طلب /api/status وتحويل الرد لـ JSON
    renderStatus(s);   // تحديث كل الصفحة بالحالة الجديدة
  }).catch(function(){   // فشل الطلب (الجهاز مش راد أو الاتصال انقطع)
    qs('connDot').classList.add('off');             // تلوين نقطة الاتصال أحمر
    qs('connText').textContent = 'Disconnected';     // كتابة "Disconnected"
  });
}
setInterval(fetchStatus, 1000);   // تكرار الطلب كل ثانية (1000 ملي ثانية) طول ما الصفحة مفتوحة
fetchStatus();                      // أول طلب فوري عند تحميل الصفحة (من غير انتظار الثانية الأولى)

// ---------------------------- control actions ----------------------------
// بتبعت أمر تحكم واحد للجهاز (زي led_on أو stop_alarm) عن طريق POST /api/control،
// وبعد الرد بتحدّث الحالة فوراً (fetchStatus) من غير ما تستنى الثانية الجاية
function sendControl(action, extra){
  const body = Object.assign({ action: action }, extra || {});   // بناء جسم الطلب {action: "..."} (+ أي بيانات إضافية لو موجودة)
  fetch('/api/control', { method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify(body) })   // إرسال الطلب كـ POST
    .then(function(r){ return r.json(); })   // تحويل الرد لـ JSON
    .then(function(res){   // معالجة نتيجة الأمر
      if (res.ok === false){ toast(res.message || 'Action blocked', 'warning'); }   // الأمر رُفض -- عرض رسالة تحذير
      fetchStatus();   // تحديث الحالة فوراً (من غير استنى الثانية الجاية)
    })
    .catch(function(){ toast('Could not reach the vest', 'danger'); });   // فشل الاتصال بالجهاز تماماً
}

// زرار "Snooze 1 min" في بوب أب الإنذار -- بيوقف الصوت دقيقة وبيقفل البوب أب
function snoozeAlarm(){
  sendControl('snooze');                                   // إرسال أمر التأجيل للجهاز
  dismissAlarmModal();                                       // قفل البوب أب
  toast('Alarm snoozed for 1 minute', 'warning');             // رسالة تأكيد للمستخدم
}
// زرار "Stop Alarm" في تاب الداشبورد -- نفس تأثير الضغط المستمر 5 ثواني على الزرار الفيزيائي
function confirmStopAlarm(){
  sendControl('stop_alarm');             // إرسال أمر التوقيف الكامل للجهاز
  toast('Alarm stopped', 'success');     // رسالة تأكيد للمستخدم
}

// زرار "Calibrate Now" في تاب الإعدادات -- بيخلي الوضع الحالي للفيست هو "الوضع الطبيعي" الجديد
function calibrateTilt(){
  sendControl('calibrate_tilt');                                      // إرسال أمر المعايرة للجهاز
  toast('Calibrated — current position is now "normal"', 'success');   // رسالة تأكيد للمستخدم
}

// ---------------------------- settings ----------------------------
// بتحمّل الإعدادات الحالية من الجهاز وتعبّي بيها حقول الفورم في تاب الإعدادات -- بتتنادى لما تفتح التاب
function loadSettingsForm(){
  fetch('/api/settings').then(function(r){ return r.json(); }).then(function(s){   // طلب الإعدادات الحالية من الجهاز
    cfg = s;                                   // تحديث النسخة المحلية (cfg) المستخدمة في renderStatus()
    qs('cfgTemp').value = s.tempAlarmC;         // تعبية حقل درجة حرارة الإنذار
    qs('cfgFanTemp').value = s.fanAutoTempC;    // تعبية حقل درجة حرارة المروحة
    qs('cfgMq2').value = s.mq2Threshold;        // تعبية حقل ثريشهولد الغاز
    qs('cfgMq135').value = s.mq135Threshold;    // تعبية حقل ثريشهولد جودة الهواء
    qs('cfgTilt').value = s.tiltThresholdDeg;   // تعبية حقل ثريشهولد الميلان
  });
}
// زرار "Save Settings" -- بتجمع قيم الحقول وتبعتهم POST /api/settings عشان يتحفظوا على الجهاز
function saveSettings(){
  const payload = {                                           // تجميع كل قيم الحقول في أوبجكت واحد
    tempAlarmC: parseFloat(qs('cfgTemp').value),                // تحويل النص لرقم عشري
    fanAutoTempC: parseFloat(qs('cfgFanTemp').value),           // تحويل النص لرقم عشري
    mq2Threshold: parseInt(qs('cfgMq2').value, 10),             // تحويل النص لرقم صحيح (أساس 10)
    mq135Threshold: parseInt(qs('cfgMq135').value, 10),         // تحويل النص لرقم صحيح (أساس 10)
    tiltThresholdDeg: parseFloat(qs('cfgTilt').value)           // تحويل النص لرقم عشري
  };
  fetch('/api/settings', { method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify(payload) })   // إرسال الإعدادات الجديدة للجهاز
    .then(function(r){ return r.json(); })                      // تحويل الرد لـ JSON
    .then(function(s){ cfg = s; toast('Settings saved', 'success'); })   // تحديث النسخة المحلية وإظهار رسالة نجاح
    .catch(function(){ toast('Could not save settings', 'danger'); });   // رسالة خطأ لو فيه مشكلة في الاتصال
}

// ---------------------------- employees ----------------------------
// بترجع أول حرفين من اسم الموظف (كابيتال) عشان تتعرض في دايرة الأفاتار بدل الصورة
function initials(name){
  return (name||'?').trim().split(/\s+/).slice(0,2).map(function(w){ return w[0]?w[0].toUpperCase():''; }).join('');   // ناخد أول حرفين من أول كلمتين في الاسم ونكبرهم
}

// بتحمّل قايمة الموظفين من الجهاز وتبني شبكة الكروت في تاب Employees -- بتتنادى لما تفتح التاب
// أو بعد أي إضافة/تعديل/حذف
function loadEmployees(){
  fetch('/api/employees').then(function(r){ return r.json(); }).then(function(d){   // طلب قايمة الموظفين من الجهاز
    empCache = d.employees || [];                              // تخزين القايمة محلياً (أو مصفوفة فاضية لو مفيش رد)
    const grid = qs('empGrid');                                  // عنصر الشبكة اللي هنعرض فيه الكروت
    grid.innerHTML = '';                                          // تفضية الشبكة قبل إعادة البناء
    if (empCache.length === 0){                                  // لو القايمة فاضية
      grid.innerHTML = '<div class="empty-state" style="grid-column:1/-1;"><svg class="ic"><use href="#ic-users"></use></svg><div>No employees yet &mdash; add the first one.</div></div>';   // عرض رسالة "لا يوجد موظفين"
      return;                                                      // الخروج من الدالة بدون بناء كروت
    }
    empCache.forEach(function(e){                                 // لكل موظف في القايمة
      const card = document.createElement('div');                   // إنشاء عنصر div جديد للكارت
      card.className = 'emp-card';                                  // إضافة كلاس التنسيق
      card.onclick = function(){ openEmployeeDetail(e.id); };       // الضغط على الكارت يفتح تفاصيل الموظف
      card.innerHTML =                                               // بناء محتوى الكارت
        '<div class="emp-avatar">' + initials(e.name) + '</div>' +     // دايرة الأفاتار بأول حرفين من الاسم
        '<div class="emp-name">' + e.name + '</div>' +                  // اسم الموظف
        '<div class="emp-role">' + (e.position || 'No role set') + '</div>' +   // الوظيفة (أو نص افتراضي لو مفيش)
        '<div class="emp-vest"><svg class="ic ic-sm"><use href="#ic-badge"></use></svg>' + e.vestId + '</div>';   // رقم الفيست المخصص للموظف
      grid.appendChild(card);                                       // إضافة الكارت للشبكة
    });
  });
}

// بتفتح بوب أب إضافة/تعديل موظف -- لو id موجود بتعبي الفورم ببياناته الحالية (تعديل)،
// لو null بتفضي الفورم (إضافة موظف جديد)
function openEmployeeForm(id){
  editingEmployeeId = id;                                       // تسجيل الـ id الحالي (null لو إضافة جديدة)
  if (id){                                                        // لو فيه id يعني تعديل موظف موجود
    const e = empCache.find(function(x){ return x.id === id; });   // البحث عن بيانات الموظف في النسخة المحلية
    qs('empFormTitle').innerHTML = '<svg class="ic ic-lg"><use href="#ic-edit"></use></svg>Edit Employee';   // عنوان الفورم "تعديل"
    qs('empName').value = e.name;                                   // تعبية حقل الاسم بالقيمة الحالية
    qs('empPosition').value = e.position;                           // تعبية حقل الوظيفة بالقيمة الحالية
    qs('empVestId').value = e.vestId;                               // تعبية حقل رقم الفيست بالقيمة الحالية
  } else {                                                        // لو مفيش id يعني إضافة موظف جديد
    qs('empFormTitle').innerHTML = '<svg class="ic ic-lg"><use href="#ic-user-plus"></use></svg>Add Employee';   // عنوان الفورم "إضافة"
    qs('empName').value = '';                                       // تفضية حقل الاسم
    qs('empPosition').value = '';                                    // تفضية حقل الوظيفة
    qs('empVestId').value = 'VEST-01';                               // قيمة افتراضية لرقم الفيست
  }
  qs('empFormModal').classList.add('show');                       // إظهار بوب أب الفورم
}
function closeEmployeeForm(){ qs('empFormModal').classList.remove('show'); }   // إقفال بوب أب فورم الموظف

// زرار "Save" في فورم الموظف -- POST لو إضافة جديدة، PUT لو تعديل موظف موجود (editingEmployeeId)
function submitEmployeeForm(){
  const name = qs('empName').value.trim();                       // قراءة الاسم المكتوب وإزالة المسافات الزايدة
  if (!name){ toast('Please enter a name', 'warning'); return; }   // لو الاسم فاضي، تحذير والخروج بدون إرسال
  const payload = { name: name, position: qs('empPosition').value.trim(), vestId: qs('empVestId').value.trim() || 'VEST-01' };   // تجميع بيانات الموظف
  const url = editingEmployeeId ? ('/api/employees?id=' + editingEmployeeId) : '/api/employees';   // تحديد الرابط المناسب حسب الحالة
  const method = editingEmployeeId ? 'PUT' : 'POST';               // PUT لو تعديل، POST لو إضافة
  fetch(url, { method:method, headers:{'Content-Type':'application/json'}, body: JSON.stringify(payload) })   // إرسال البيانات للجهاز
    .then(function(r){ return r.json(); })                          // تحويل الرد لـ JSON
    .then(function(){
      closeEmployeeForm();                                           // إقفال بوب أب الفورم
      closeEmployeeDetail();                                         // إقفال بوب أب التفاصيل (لو كان مفتوح)
      loadEmployees();                                               // إعادة تحميل قايمة الموظفين عشان تتحدّث الشبكة
      toast(editingEmployeeId ? 'Employee updated' : 'Employee added', 'success');   // رسالة نجاح مناسبة لنوع العملية
    })
    .catch(function(){ toast('Could not save employee', 'danger'); });   // رسالة خطأ لو فيه مشكلة في الاتصال
}

// بتفتح بوب أب تفاصيل موظف -- بتجيب بياناته + قراءات الفيست الخاصة بيه (لو متاحة) وتعرضهم
function openEmployeeDetail(id){
  fetch('/api/employee?id=' + id).then(function(r){ return r.json(); }).then(function(d){   // طلب بيانات موظف معين + قراءات فيسته
    const e = d.employee;                                           // بيانات الموظف الأساسية
    qs('detName').textContent = e.name;                              // عرض اسم الموظف
    qs('detRole').textContent = (e.position || 'No role set') + ' · Vest: ' + e.vestId;   // عرض الوظيفة ورقم الفيست
    const grid = qs('detReadings');                                  // عنصر الشبكة اللي هنعرض فيه القراءات
    grid.innerHTML = '';                                              // تفضية الشبكة قبل إعادة البناء
    if (!d.live){                                                     // لو مفيش بيانات لحظية لرقم الفيست ده
      grid.innerHTML = '<div class="empty-state" style="grid-column:1/-1;padding:16px 0;">No live data for this vest ID right now.</div>';   // رسالة "مفيش بيانات حية"
    } else {                                                          // لو فيه بيانات لحظية
      const live = d.live;                                              // القراءات الحية
      const items = [                                                   // بناء قايمة من [اسم، قيمة] لكل قراءة
        ['Temperature', live.temp==null?'––':live.temp.toFixed(1)+'°C'],     // الحرارة (أو -- لو مفيش قراءة)
        ['Humidity', live.humidity==null?'––':Math.round(live.humidity)+'%'],   // الرطوبة (أو -- لو مفيش قراءة)
        ['Air Quality', live.mq135],                                         // جودة الهواء
        ['Gas / Smoke', live.mq2],                                           // الغاز/الدخان
        ['Fire', live.flame ? 'DETECTED' : 'Clear'],                         // حالة اللهب
        ['Tilt', live.tiltDeviation.toFixed(1)+'°']                          // درجة الميلان
      ];
      items.forEach(function(it){                                      // لكل عنصر في القايمة
        const d2 = document.createElement('div');                         // إنشاء div جديد
        d2.className = 'stat';                                            // إضافة كلاس التنسيق
        d2.innerHTML = '<div class="label">' + it[0] + '</div><div class="value">' + it[1] + '</div>';   // عرض الاسم والقيمة
        grid.appendChild(d2);                                             // إضافة العنصر للشبكة
      });
    }
    qs('detEditBtn').onclick = function(){ closeEmployeeDetail(); openEmployeeForm(e.id); };   // زرار التعديل: قفل التفاصيل وفتح فورم التعديل
    qs('detDeleteBtn').onclick = function(){ deleteEmployee(e.id); };   // زرار الحذف: استدعاء دالة الحذف
    qs('empDetailModal').classList.add('show');                       // إظهار بوب أب التفاصيل
  });
}
function closeEmployeeDetail(){ qs('empDetailModal').classList.remove('show'); }   // إقفال بوب أب تفاصيل الموظف

// زرار "Delete" في تفاصيل الموظف -- بعد تأكيد، بتبعت DELETE وتحدّث القايمة
function deleteEmployee(id){
  if (!confirm('Remove this employee?')) return;                 // طلب تأكيد من المستخدم قبل الحذف، والخروج لو رفض
  fetch('/api/employees?id=' + id, { method:'DELETE' })            // إرسال طلب حذف للجهاز
    .then(function(r){ return r.json(); })                          // تحويل الرد لـ JSON
    .then(function(){
      closeEmployeeDetail();                                         // إقفال بوب أب التفاصيل
      loadEmployees();                                                // إعادة تحميل القايمة عشان يختفي الموظف المحذوف
      toast('Employee removed', 'success');                          // رسالة تأكيد الحذف
    });
}

// close a modal by tapping its dark overlay -- the alarm modal needs its own
// dismiss function (not a plain class toggle) so it doesn't instantly pop back
// open on the next status poll.
// قفل أي بوب أب بالدوسة على الخلفية الغامقة حواليه -- بوب أب الإنذار له معاملة خاصة
// (بينادي dismissAlarmModal() بدل إقفال عادي) عشان ما يفتحش تاني فوراً في أول poll جاي
document.querySelectorAll('.modal-overlay').forEach(function(ov){   // لكل بوب أب في الصفحة
  ov.addEventListener('click', function(e){                            // إضافة مستمع ضغطة للخلفية الغامقة
    if (e.target !== ov) return;                                         // لو الضغطة كانت داخل الصندوق نفسه (مش الخلفية)، تجاهل
    if (ov.id === 'alarmModal') dismissAlarmModal();                      // بوب أب الإنذار له دالة إقفال خاصة
    else ov.classList.remove('show');                                    // باقي البوب أبات: إقفال عادي بإزالة الكلاس
  });
});
</script>
</body>
</html>
)rawliteral";
