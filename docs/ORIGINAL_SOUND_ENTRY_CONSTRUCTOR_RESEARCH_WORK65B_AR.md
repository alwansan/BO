# Work65B — constructor الحقيقي للمداخل الخارجية: حدود المصدر والخطوة التالية

النطاق مختبر فقط؛ لا تعديل production أو AI أو assets أو handoff/state.

## اكتشاف مصدر جديد

فُحص المصدر الخاص المولد في مختبر lifecycle المحلي، مع مختبر campaign ومرجع
PC المحلي `pcref/src/recomp_manual.c` (مسار `black_p2_banks_take`)،
المثبت على `b2512fafd3e181e4febfb298f297245b845ef628`.
لا تُنشر أجسام الأصل أو bytes اللعبة هنا.

* `0020BC40` يطلب root بحجم `0xD3F8` عبر `001F3FC0`، ثم يمرر
  root+`0xB308` إلى `00013C70` قبل نشر root في `002D0D60`.
  هذا حجم طلب المصدر، **ليس** generation أو إثبات تحرير runtime.
* `00013C70` يركب vtables فقط: 64 عنصرًا بخطوة `0x48` ثم 37 عنصرًا
  بخطوة `0x54` عند manager+`0x1200`، vtable الأخيرة `0x28D050`.
  لا يهيئ voice/flags/marker؛ ليس constructor كاملًا صالحًا لاستدعاء P2.
* `000BA5D0` ليس initializer بديلًا: يوزع update على `000B8510`
  و`000B8640`، والأخيرة تعتمد على الحالة الموجودة وvirtual+`0x0C`.
* `000BA6B0` يختبر availability عبر virtual+`0x18` ثم يحجز bit1.
  builder `00152180` يدمج نفس البحث، وينشر records عند pool+`0x284`
  ثم يضبط marker+`0x34`. عند نفاد الخانات، مساره يمر بقيمة صفر قبل كتابة
  marker؛ لذلك **لا تجربة استدعاء builder مع جدول محجوز/غير مثبت السعة**.
* `00141560` و`001417B0` يحتفظان ببت الحجز بعد stop/reset؛ اختفاء
  records لا يجيز إعادة استخدام slot أو تحرير root.

## أداة تحقق قابلة للإعادة

`coop/engine_lab/sound_entry_source_contract.py` تفحص أشكال المصدر لهذه
الحدود وتصدر booleans فقط. drift يفشل؛ النجاح لا يجيز guest call ولا
يثبت lifetime. الاختبارات تستخدم fixture مؤلفًا، لا أجسام الأصل.

```sh
python3 -m unittest discover -s coop/engine_lab -p test_sound_entry_source_contract.py -v
python3 coop/engine_lab/sound_entry_source_contract.py /private/generated/game
```

تحقق 2026-11-29: الاختبارات الأربعة PASS، وجميع أشكال المصدر السبعة
مطابقة في `bo-private-android-lifecycle-generated.GrCvzb/generated/game`.
`runtime_ownership_proven=false` و`guest_calls_authorized=false`.
لا build أو runtime أو dispatch؛ مسار campaign المذكور في التكليف يحوي
object files في `gen` لذلك فُحصت نسخة المصدر الخاصة المولدة المتاحة أعلاه.

## الخطوة التنفيذية الدقيقة — ليست مراقبة endpoints أخرى

1. حل vtable `28D050` من **الصورة الخاصة المطابقة** إلى virtual+`0x18`
   وvirtual+`0x08` وinitializer إن وجد. تتبع كتابات الحقول
   +`0x30/+0x34/+0x38` من بداية root حتى أول reservation، لا تخمين zero-init.
2. تتبع allocator `001F3FC0` الخاص بطلب root وحالته السابقة، والـrelease
   المقابل الذي يبطل root/manager. لا تستخدم system-allocation generation
   على interior manager.
3. عند معرفة الانتقالات، التجربة المحدودة المطلوبة هي reservation transaction
   مستقلة لـP2: إثبات initialized slot حي وغير مملوك لـP1، تسجيل انتقال
   available→reserved **عند الكتابة الأصلية** وربطه بمالك/scene generation،
   publication وbinding إلى records مستقلة ثم detach ثم release الحقيقي.
   loss/overlap/reuse أو استثناء بعد أول mutation يعزل المالك بلا shallow undo.
4. لا استعارة records/voice من P1، لا استدعاء `00013C70` أو
   `000BA5D0` باعتبارهما constructor، ولا clear-bit يدوي. قبل حسم (1–2)
   يبقى missing constructor/reservation lifecycle blocker صريحًا.

بعد ذلك فقط: زناد P2 الطبيعي بلا bypass، ammo/voice مستقلان، P1 restore،
retirement/reload وcallback concurrency، ثم تطبيق 2–4 لاعبين. لا runtime
ownership أو صوت أو gameplay مثبت من فحص المصدر هذا؛ production مغلق.
