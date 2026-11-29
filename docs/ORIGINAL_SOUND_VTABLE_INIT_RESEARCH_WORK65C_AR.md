# Work65C — حل vtable ومرحلة إنشاء موارد المداخل الخارجية

## النتيجة وحدودها

فحص read-only للصورة الخاصة المطابقة SHA1
`c5bfed25449c8212d7a976f15246e87ead57713f` وللمصدر المولد الخاص في
`bo-private-android-lifecycle-generated.GrCvzb/generated/game`.
لا bytes أو أجسام أو تعليمات أصلية منسوخة في هذه الوثيقة. لا guest calls جديدة،
ولا build أو production activation. ملفات Work65B الثلاثة لم تُعدل.

## methods المثبتة من metadata والمصدر

الجدول `0x28D050`، **سبعة مواضع مراجعة فقط**؛ لا نفترض طول الجدول ولا
نضم pointers الجداول المجاورة إليه:

| vtable offset | الأصل | العقد المستخلص من المصدر، لا تصريح استدعاء |
|---|---|---|
| +00 | `000BB610` | ECX=entry، argument واحد؛ يغلف `000BB3F0` لتحديث parameters. ليس constructor. |
| +04 | `000BCC30` | ECX=entry، argument واحد؛ يمر إلى `000BC860` بوضع EAX=0. مسار إعداد/بدء صوت على موارد موجودة. |
| +08 | `000B7E20` | ECX=entry؛ يوقف voice عند +38 ويفصل binding ويصفر state+2C، **يحفظ reservation bit1** في flags+30، ويعيد 1. ليس destructor ولا release للحجز. |
| +0C | `000B7E10` | انتقال إلى `000B7C70`: فحص حالة الصوت القائمة. |
| +10 | `000B9990` | يعيد argument واحدًا دون إنشاء مورد؛ لا يُسمى allocator. |
| +14 | `000B99A0` | ECX=entry وargument متجه؛ يطبقه على voice+38. ليس initializer. |
| +18 | `00013BA0` | ECX=entry؛ available فقط عندما reservation bit1 غير مضبوط و`000B7C70` لا يبلغ playing. لا يحجز بمفرده. |

جدول الحالات الخاص بـ`000B7C70` عند `0xB7CB8` تأكد بأربعة targets:
الحالات 0/1/3 تشترك في الفرع `000B7C80`، والحالة2 في `000B7CAB`.
الأولى تعتمد على flags/voice query، والثانية على bit3 في flags؛ الحالات خارج
0..3 ترجع false. إذًا availability ليست فحص reservation/count وحده، وقد
تدخل backend query. لا نناديها كمحاكاة لحجز.

`000BBBB0` مختلف عن virtual+08: يوقف/يفصل voice ويصفر **كامل** flags+30
مع state+2C. لا يحرر voice+38 أو الموردين +3C/+40. مصدره مفيد لفهم
فك الحجز، لكنه ليس cleanup عامًا أو إذنًا لإعادة استعمال slot تخص مالكًا آخر.
وكذلك `000BA740` يعيد ضبط37slots مع **إبقاء** bit1؛ ليس release.

## اكتشاف initializer المفقود

السلسلة الطبيعية المرئية:

`000BE280 → 000BE200 → 000BDD60 → 000B7F70`

* `000BE200`: ESI=root، EAX=configuration؛ يمرر manager=root+B308
  وconfiguration+4 إلى `000BDD60`. ويهيئ موارد أخرى بعدها.
* `000BDD60`: EAX=configuration، أول stack argument=manager؛
  يهيئ mutable fields لعدد37slots بخطوة54، بدءًا من slot+8، ويستدعي
  `000B7F70` **لكل slot**. يصفر state+2C وflags+30 وmarker+34؛
  لا يعيد بناء vtable المثبتة سابقًا.
* `000B7F70`: ينشئ voice عبر `0008D2A0`، وموارد معلمات مرتبطة عبر
  `000833D0/00081E30`، ثم يربطها عبر `0008E590`. يعيد الموارد إلى
  out-parameters: في caller الطبيعي تتجه إلى slot+38/+3C/+40،
  وتملأ خريطة المعلمات عند slot+44.
* `000BDD60` **ليس constructor لكل لاعب**: بالإضافة إلى37slot ينشئ15
  موارد أخرى للمدير، ثم يهيئ مديرًا/حالة globals عبر `000BD9B0` ومسار
  `000BD380`. لا تستدعِه ثانية على مدير P1 أو على manager مصطنع.

هذا يحسم أن `141380/141AD0` وحدهما لا ينشئان external entries. كما يحسم
أن تنفيذ vtable+04 على slot غير مهيأة لا يعوض إنشاء voice+38.

## root allocator: فرعان، لا free موحد

`0020BC40` يطلب root بحجمD3F8 من `001F3FC0`، ثم يثبت manager vtables
قبل publication. `001F3FC0` يتلقى EAX=allocator context وEDI=size:

* فرع يمر إلى `000A1E2F → 000A1E03` (تخصيص heap مع مسار retry).
* فرع يستخدم descriptor من context+364، محاذاة+14، cursor+10،
  end+0C وlast+18؛ يحرك cursor ويعيد بداية القطعة. هذا bump allocation،
  لا system allocation منفصلة لكل root، ولا دليل free مستقل.

لا يوجد generation ثابت لكلتا الحالتين في المصدر الذي راجعناه، ولا جرى إثبات
مسار إبطال arena/تحرير root. لا تُمرر interior manager إلى system allocator
ledger. إعادة ضبط صوت أو عدم تغير pointer عبر restart لا يحلان هذا القيد.

## التجربة الأصلية التالية: إنشاء/حجز مستقلان، لا endpoint observer

الـinstrumentation التالية يجب أن ترتبط **بالسلسلة الطبيعية أعلاه**، لا تضيف
guest constructor call الآن:

1. حول natural `000BDD60`، اربط manager بعمر root allocator الفعلي
   وفرعه؛ سجل initialization epoch مستقلًا قبل أول slot reservation.
2. حول natural `000B7F70`، original مرة واحدة، سجل internally روابط
   out-parameters الثلاثة لكل واحدة من37slots، تحقق من uniqueness وعدم
   alias داخلها وبين المالكين. صدّر counts فقط، لا handles أو pointers.
   إذا أُعيد initializer على نفس manager فلا ترث epoch قديمة.
3. قبل كتابة reservation الأصلية في helper أو builder-inline، اربط slot
   بالـepoch والمالك، ثم تحقق من transition/readback. لا تعتبر
   virtual+18 أو snapshot post-builder دليل انتقال.
4. عند P2، يلزم اختيار slots **المهيأة أصلًا وغير المحجوزة** ثم الحجز الأصلي
   الموثق، records مستقلة وربط أصلي؛ لا cloning لvoice منP1 ولا إعادة
   إنشاء المدير العام. يلزم أولًا ربط factory المؤلف بهذا reservation transaction
   وإثبات السعة قبل أية mutation؛ لا ندعي أنه منفذ الآن.
5. retirement لا يكتمل عند virtual+08 أو `141560/1417B0`؛ يلزم source
   caller الذي يفك حجز **المالك نفسه**، ثم callback/voice quiescence.
   عمر root يبقى محجوبًا حتى إيجاد arena-reset/heap-free المقابل.

**العائق المحدد المتبقي:** provenance/lifetime للـroot والـvoice resources،
وسلامة ملكية الانتقال عند reservation/release، لا هوية availability أو
initializer بعد الآن. لا speculative `000BDD60/000B7F70/000BBBB0` calls.

## أداة metadata والتحقق

`coop/engine_lab/sound_entry_vtable_metadata.py`: SHA1 ثابت في CLI،
section/raw bounds ورفض mapping ملتبس، مقارنة7methods و4state targets،
executable-section checks. يطبع booleans/counts فقط؛ لا تفريغ pointers مجهولة.

```sh
python3 -m unittest discover -s coop/engine_lab -p test_sound_entry_vtable_metadata.py -v
python3 coop/engine_lab/sound_entry_vtable_metadata.py /private/default.xbe
```

2026-11-29: الاختبارات6 PASS؛ الصورة الخاصة اجتازت7/7methods و4/4states
وجميع targets executable. runtime_ownership_proven=false،
guest_calls_authorized=false. لا تشغيل P2 أو صوت فعلي مثبت.
