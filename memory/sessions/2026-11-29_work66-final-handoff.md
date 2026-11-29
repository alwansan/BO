# تسليم Work66 — 2026-11-29

## الهدف والحالة
Start واحد يدخل جميع أعضاء الغرفة عالم BLACK الأصلي نفسه، بأجسام مستقلة وقتال وتفاعل وأهداف وتقدم حملة مشترك. **غير مكتمل**. لا APK قبول أو طلب تجربة هاتف جزئية.

فرع الكتابة الوحيد `experiment/black-coop`. حافظ على AI والأصول والحفظ والمنظور المحلي. `BO_COOP_ENABLE_GUEST_PART_APPLY=0` ومسار منافذ البشر الإنتاجي غير مفعلين. لا تفتح readiness بسبب اختبارات أو غرفة أو مشاهد محلية متشابهة.

## آخر نتيجة المحاكيين
- APK مصدر `216abd1`، بناء [46245843405](https://github.com/alwansan/BO/actions/runs/46245843405) ناجح، SHA256 `ec48696fa8479d486cc9e529a0ca3e834dcbda7a8e2a19bea4f436361ac4258c`، 22137287 بايت.
- تشغيل [46247006864](https://github.com/alwansan/BO/actions/runs/46247006864)، runner `21e384d`: HOST/JOIN/Start وقبول موارد المرحلة ناجحة. **ليس عالمًا مشتركًا**.
- على الجهازين: `OriginalSceneContinuity reason=1 deltaBucket=4` متكرر، ثم reason6؛ هذه فجوات **أكثر من ثانية** تبطل حد350ms ثم لا يسمح لشاهد منتهٍ بإعادة بدء السلسلة. ليست مشكلة تغير الهوية في هذه المشاهدات.
- يبدأ الماسك1007 ويتناوب495 ثم487 و503. لا READY/COMMIT للطرفين.
- إصلاح نقطة بدء جمع الموارد `3a4393d` مثبت: يبدأ الجمع مرة عند stream الأصلي لا frontend قبل الفيلم، دون تغيير15/45 ثانية. إصلاح retention `9ed0045` لا يكفي مع فجوات المحاكي.
- الخطوة التالية: تصميم دليل استمرارية محلي مرتبط بإطارات/عمر المحرك الأصلي، مستقل عن wall-clock الخاص بحداثة الشبكة. **لا توسع مهلة350ms عشوائيًا ولا تفترض أن root ثابت يعني عمرًا مستمرًا**. إثبات انقطاع العينات لا يبرهن عدم teardown بينهما.

## موارد صوت P2
- نجح natural initializer فعليًا:37 صوتًا و37 مورد معلمات و37 map مميزة، بلا null أو alias. لا يعني ذلك أن P2 يملكها.
- الأدوات `natural_sound_init_*` و`sound_transition_*` و`typed_sound_vector_*` تحفظ original calls مرة واحدة، لا تضيف guest calls أو كتابة أصلية.
- أحدث تجربة typed: exit0/2400 إطارًا، restart queued/relinked، دون JNI/JVM/mutex warnings. `_Exit` القديم لا يثبت teardown طبيعيًا.
- متجه144: حجز2/نشر2/مسح علم2/اعتزال2. متجه14C: نفس الأعداد. متجه84:0. سجلات P1 ذات12بايت: حجز4/نشر4 لكن تحرير0.
- إعادة حجز لمالك جديد2 وcross-kind reuse2؛ مجهول الملكية31. رفض113:29missingRelease و28 لكل موقع اكتساب/مسح من ثلاثة مواقع. لا تصلح التاريخ من endpoint.
- التالي: حل الحجوزات غير المنسوبة وربط التخصيص/الحجز الحصري بموارد P2 الفعلية، ثم firing واستعادةP1 وretirement. لا cloning لمقابض voice ولا استدعاء BDD60 مرة ثانية على المدير العام.
- المصدر: `docs/ORIGINAL_SOUND_VTABLE_INIT_RESEARCH_WORK65C_AR.md`؛ جدول28D050+18 availability لا reservation، +08 stop لا release. تهيئة BDD60/B7F70 عامة، allocator1F3FC0 له heap/arena ولا free موحد مثبت.

## تطبيق عنصر المضيف عند الضيف
- Work62 التاريخي أثبت exact adapter وتغير collision hit→miss؛ **لكن** live JNI يولد TLS event من جزء الضيف المعاين ولا يقرأ external transition في ذلك المسار. ليس دليل فعل مضيف مستقل.
- تجربة abort-before الأولى SIGSEGV بعد≥1500 إطارًا. checkpoint3 لا يحدد الخيط المنهار.
- فحصا JNI مستقلان (OpenJDK/Android headers) exit0، signals unchanged؛ exact trace لاحق أكملNewObject وشروطScene الستة دونsignal، فسببSIGSEGV القديم غير محسوم.
- صُحح runner بإضافة survey1 وtarget-ray-hit1؛ سابقًا counter يتصفر ولا يعاد ملؤه.
- أحدث corrected abort-before: timeout/-9 بعد≥3060 إطارًا، JNI checkpoints1..4، scene[1,1,1,1,1,1]؛ TLS/apply/ABORT markers كلهاfalse. لا تشغلabort-readback قبل فهم هذا الانتظار.
- أضيف إلى `PrivatePartAuthorityFixture.java` تشخيص مراحل محدود32 تغيرًا بلا أسرار؛ **تجميع Java ناجح، لم يُشغّل هذا التشخيص في المحرك بعد**.
- أول خطوة قابلة للتنفيذ لهذا المسار: تجميع fixture المعدلة في classes معزولة ثم تشغيل bounded abort-before لمعرفة phase المنتظرة؛ لا fakeREADY أو مهلة أطول. بعد إصلاح التجربة يلزم فعل host مستقل حقيقي.

## الأدوات والاختبارات
- `coop/engine_lab/GUEST_PART_EXPERIMENT.md`
- `coop/engine_lab/NATURAL_SOUND_INIT_EXPERIMENT.md`
- `coop/engine_lab/SOUND_TRANSITION_EXPERIMENT.md`
- `coop/engine_lab/TYPED_SOUND_VECTOR_EXPERIMENT.md`
- آخر تسليم:50visual tests و7guest tests و7typed Python tests ناجحة؛ fixture javac ناجح؛ pinned preparation10 ناجحة في دفعة216abd1، والعمال تحققوا من native ASan/UBSan.
- العمال توقفوا عند حد الاستخدام؛ **لا تفترض وجود عامل نشط**. جميع التجارب المذكورة أعلاه انتهت ولها نتائج. لا APK/build/dual معروف معلق عند التسليم.

## استعادة الملفات الخاصة
هذه المسارات خاصة ومؤقتة وليست اعتمادًا دائمًا على GitHub:
- paired evidence: `/tmp/opencode/bo-revoke-dual-46247006864-k98631zt/evidence/private`
- typed trial: `/tmp/opencode/bo-typed-sound-vectors-e1k5efck/trial/aggregate.json`
- corrected guest trial: `/tmp/opencode/bo-guestpart-corrected-abort-before-20261129-a/aggregate.json`
- authored original lab: `/tmp/opencode/bo-android-campaign.LRBGg5EP`

لا ترفع raw logs أو الصور أو ISO/XBE أو classes/libraries أو identity/keys. المحاكي يرفع الأدلة الخاصة مشفرة؛ استخدم collector وسجل التشغيل لاستعادتها عند توفر مفتاح المالك، لا تتوقع وجود `/tmp` في جلسة جديدة. الأدوات والخطوات المصدرية والأدلة المجمعة الآمنة موجودة في الفرع.
