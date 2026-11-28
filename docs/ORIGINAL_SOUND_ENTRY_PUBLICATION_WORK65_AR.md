# Work65 — تصحيح تشخيص جداول صوت P2

## نتيجة فحص المصدر الأصلي — لا تشغيل سلاح ناجح بعد

المراجعة المحلية للمصدر الأصلي المولد، دون نشره، تبيّن أن `001480F0 → 001417B0` **مسار تفكيك/إعادة ضبط**. صفر المداخل بعده متوقع ولا يثبت فشل تحميل غير متزامن. تسمية `STOCK_SOUND_TABLE_LOAD` القديمة كانت خاطئة؛ لا تعاد الاستعانة بها كدليل تحميل.

`00141560` هو حد استبدال/ربط الجدول، و`00147FD0` مستدعٍ أصلي يربط سجلات المجموعة بالصف المختار. السجل **12 بايت**، ومؤشر المدخل في الكلمة الأولى. الجدول ليس مصفوفة مؤشرات بخطوة4. المجموعة الأصلية المرصودة عندpool+0x284/count+0x344 مرجع مصدر فقط؛ لا ترسلها عبر الشبكة ولا تنسخ مؤشرات P1 إلىP2.

في المختبر المؤلف `PrivateAudioPoolExercise` ينشئ ستةsoundwrappers وأربعةbankobjects ويتحقق من التسجيل بالمدير، لكنه لا ينشئ مجموعةentryrecords الكاملة أو ينفذمرحلة الربط الأصلية لها. تسجيل عشرةأغلفة لا يساوي سلاحًا مسموعًا صالحًا. المداخل الخارجية تحملvoicehandles وحالةmutable؛ استعارتها منP1 تخرق الاستقلال والاعتزال.

## التغيير المنفذ

صُححت قراءتاstride في المختبر الخاص وتسميةreset دون تعديلالأصلأوإضافةguestcall. أداة استعادة الكود المؤلف:

```sh
python3 coop/engine_lab/sound_audit_correction.py /path/to/authored/lab
python3 -m unittest discover -s coop/engine_lab -p test_sound_audit_correction.py -v
```

تتحقق الأداة منكلanchorsقبلأيكتابة وترفضdrift. لا تقرأbinary/generatedoriginal/assets/save/logs. الاختبارات الثلاثةنجحت، وطابقت الأداة الملفين الخاصينبعدالتعديل. بدأbuildPICمصَحّح؛ نتيجته معلقة.

## المطلوب قبل التفعيل

### تصحيح نطاق الربط وإعادة المرحلة — متابعة17ccae9

`00141560` ليس ربطًا فقط: يفصل/يوقف مداخل الصف القديمة قبل استبدال المجموعة، ويحتفظ ببت الحجز. لذلك رصد binding لا يثبت تحرير مورد المالك. الاستدعاء الكامل `001480F0` يأتي من مرحلة تنظيف ضمن `001554D0` والمدخل المتداخل `0015570D`؛ توجد أيضًا عمليات تحرير خانات مباشرة في تلك المرحلة. الرمز المرصود مربوط فعلًا، لكن صمته أثناء restart الناجح لا يثبت بقاء المجموعة ولا تحريرها.

طلب `RestartLevel` يمر عبر dispatcher أصلي `00112F30` إلى handler غير مباشر لم تُحسم هويته بعد. الخطوة التنفيذية التالية مراقبة root/pool/generation ومراجع الخانات عند initial membership/removal/relink، بقيم مساواة/تغير فقط؛ matching endpoints ليس إثبات عمر مستمر. لا تفعيل P2 أو إعادة استخدام خانة من flags أو count وحدهما.

## مراقبة البناء الطبيعي المنفذة

أضيف `original_sound_slot_audit.hpp`، فاحصread-onlyيفكrecords12ويحصيالخاناتالمطابقةوالتكراروخارجالمصفوفةوالعناوينالداخليةوreservationmask`1`وmarker/voice. لايُخرجأيpointerولاready؛ `lifetimeProven=false`دائمًا، ويُسقطالعداداتالجزئيةعندreadfailure. اجتازtestC++بـASAN/UBSANو`-Wall -Wextra -Werror -pedantic`بعدمراجعةقناعالحجز.

`original_sound_slot_observer.inc` أُدرجفقطفيالكودالمؤلفللمختبرالخاص: يراقبقبل/بعدnatural00152180باستدعاءالأصلمرةواحدة، وبحد12pass، وبعدnatural00141560عندsourceauditالموجود. لايحجزslotsولايناديguestجديدًاولايثبتlifetime. أدواتالاستعادة تدعم `--observe`وترفضإعادةinstrumentation.

build50/50والـsharedlinkنجحا. أولمحاولةJVMرفضتdlopenمنمسارnamespaceغيرمسموحقبلengineframes؛ أُعيدتبنسخةمؤقتةفيمسارالمضيفالمسموحكماWork60، معXcheck:jni/Xint/SerialGC، runtimeمعلقحتىنتيجته. لايُحتسبفشلnamespaceكفشلصوتأومحرك.

**تحديثالمصدر:**00152180يبنيwrappersثميرزفسlotsمنmanagerarray(37خانة/0x54بايت)بفحصavailabilityvirtual+0x18. 000BA6B0يرزفخانةكـhelperبـEBXmanager/EAXslot-or-zero، لكنbuilderيدمجالمسحلذلكhookhelperوحدهلايغطيP1. هذهخاناتمحركmutableمُهيأةمسبقًا، لاheapallocلكلمدخل. constructorمديرهاوعمرالحجز/الإطلاقلكلمالكمازالامطلوبين؛ لااتصالguestجديدمنهذهالمعلوماتوحدها.

**نتيجةbuild:**المختبرالمصححاجتاز50/50وحداتوربطsharedlibrary. هذاhost-PICللمحركالأصليوليسAPKأوزنادP2أوصوتمثبت.

حدودmembershipالمصدريةللرصدفقط:managerهوgameRoot+0xB308حيثgameRootمنR32(0x2D0D60)، والـ37slotsتبدأmanager+0x1200. الحجزORbit1في+0x30، وbuilder00152180يضبط+0x34إلى1(ليسhelper000BA6B0وحده). readableextent0x1E24ليسallocationsize. مديرembeddedلايجوزإرسالعنوانهالداخليإلىCoopSystemAllocationGenerationكماإنهbaseمستقل؛ موجودالـrootarenaledgerالحاليلميثبتعمرgameRoot. التاليtransparentobserverعندnatural00152180وبعده00141560لرصدالعضويةوالحجزوالـvoice؛ لااستدعاءavailabilityvirtualكمحاكاةحجزولاإضافةwritesمنmetadataوحدها.

1. تتبّع constructor/allocator للمداخل الخارجية عندpublicationالأصلي، معprovenance/generation لا مجردانتماءaddressداخلrow.
2. إنشاءمداخلP2 مستقلة حقًا، ثمربطها بالحد الأصلي الموثق ومنعaliasمعP1.
3. اختبرزنادP2الطبيعي بلاaudio-bypass: populatedrecords، انتماءvoiceمستقل، تغيرammo، P1restore ثمretirement/reload وcallbackcoverage.
4. بعدها فقط موفرP2scene-owned وتفعيلpadreadinessمنه، ثماختبارالتطبيقينوالأجساموالعالمالمشترك.

فحصالمصدر والتجميع ليسا إثباتًا لصوت فعلي أو مسار سلاح ناجح. productiongatesتبقىمغلقة.
