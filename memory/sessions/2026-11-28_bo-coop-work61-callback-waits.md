# Work61 — رصد انتظار callbacks الأصلية

## النتيجة

## توسيع host waits/locks — معلق

**نجحت معايرة النشاط:** build50/50، exit0/minimum_frames1800، `HOST_AUDIT_ACTIVITY 88486 17445676`؛ كلا hookين نشط في runtime. owner callbacks[3,1048,2]، guest/covered-host waits وplain lock attempts داخل callbacks كلها0، مع رفض lease القديم وقبول الحالي وإعادة العناوين1/1. SHA256 العلامات `ea04e6090bbc4510b486f5cef10876197082f436ee1e7850a2fc379105ce0f4d`. هذه المعايرة تمنع تفسير الصفريات بأنها عدم ربط للمراقبات؛ لا تثبت تغطية جميع mutex forms أو synchronous I/O أو مكتبات المضيف أو مسارات محرك غير مجربة.

التالي تركيب محول أجزاء إنتاج opt-in ضمن هذه الحدود وبفحوص JNI/مشهد/generation قبل وبعد وreadback/quarantine، ثم source-stage/Android compile واختبارات rollback/abort/reload المتكاملة قبل تفعيل مدروس. لا يوجد writer إنتاج مفعل أو عالم هاتفين أو APK جديد؛ موارد اللاعبين والقتال والعالم المشترك الأوسع لم تكتمل.

اكتمل أول تشغيل: build50/50، exit0/minimum_frames960، owner callbacks[3,181,2]، guest waits[0,0,0] وhost waits[0,0,0] وplain lock acquisition-attempts[0,0,0] داخل callbacks؛ lifecycle وإبطال lease وإعادة العناوين نجحت. SHA256 العلامات `a1a138b3c46b1705aa831d438e3dacf6583fc245126b161a9cbf61528e20d1fe`.

أضيف total runtime activity count للـhost wait/lock hooks، وبدأ تكرار يشترط `HOST_AUDIT_ACTIVITY waits locks` بقيمتين موجبتين للتأكد من أن hooks المرتبطة تُنفذ فعلًا، لا مجرد صفريات داخل callbacks. النتيجة معلقة؛ هذا لا يحول sampling إلى coverage عامة أو lock-order proof.

- أضيفت أداة المصدر `coop/analysis/instrument_publication_host_waits.py --runtime <disposable-sdk-runtime>`؛ لا تستعملها على checkout مرجعي/ملفات مالك. تضع observer comma-expression حول wait/wait_for/join/sleep_for وتحافظ على مسار control-flow، بما فيه single-line if وpointer receiver؛ وتراقب plain mutex ctor arguments فقط. لا تعيد كتابة جسم الانتظار أو القفل.
- طُبقت على staging الخاص:16wait expressions و162plain lock constructors. كلا hookين يعد فقط أثناء أجسام publication callbacks الأصلية، ويصدر HOST_COUNTS لكل kind. counters الخاصة بالأقفال محاولات acquisition لا إثبات امتلاكها أو ترتيب أقفال كامل.
- نجح fixture اصطناعي pointer cv وsingle-line if مع clang++ C++20 -Wall/-Wextra/-Werror/-fsyntax-only، وأنتج1wait و1lock. بدأ build50 ثم restart أصلي بالاسم `campaign-work61-host-waits`؛ النتيجة معلقة.
- الحدود: إجمالي source sites ليس إثبات تنفيذها جميعًا أو ربط جميع ملفات runtime. لا covers unsupported mutex forms أو synchronous file I/O أو external host libraries. لا تعتبر صفر observed waits سلامة عامة، ولا أقفال قليلة برهان عدم inversion.

- build50/50 ثم relink exit0/minimum_frames960، lifecycle2130→2131→2132→2133؛ الجيل القديم مرفوض والحالي مقبول، والعناوين معادة1/1.
- owner-thread counts للـunlink/poll/link `[3,186,2]`، خارج الخيط0 مرصود. guest wait-import counts داخل أجسامها `[0,0,0]` لواجهات الانتظار/التأخير الست المحددة.
- SHA256 العلامات الآمنة `680a991efe1f73f159801f597ebedab52bc2bf50e1cc84bf5bfb015efbd70358`. تحقق timestamp أن objective-probe.o وxboxkrnl.o وcheats.o أعيد تجميعها بعد مصادر instrumentation النهائية. stack نوع callback bounded32 يحافظ على النوع عند التداخل.
- هذه مشاهدة restart واحد فقط؛ لا إثبات host waits أو كل مسارات المحرك، ولا تفعيل كاتب الإنتاج أو APK. التالي source-backed host wait/lock-order coverage أو تجنب احتفاظ callback بالقفل عبر جسمه الأصلي قبل اختيار نمط الإنتاج.

- الأساس العام `a8f7e9a`؛ نجاح writer contention وTLS/JNI وreload محفوظ في Work60. كاتب الإنتاج غير مفعل.
- أضيفت instrumentation خاصة في objective-probe.cpp: depth/kind محليان للخيط حول أجسام callbacks الأصلية unlink001EB1F0/poll001EB7F0/link001EB440، وعداد wait لكل نوع. لا عناوين أو قيم انتظار تُصدر.
- build-host.py يضيف enter/leave حول __imp الأصلية فقط داخل staging، ويضيف مراقبًا إلى ست guest imports في SDK الخاص: KeDelayExecutionThread، NtWaitForSingleObject/Ex، NtWaitForMultipleObjectsEx، KeWaitForSingleObject/MultipleObjects. كل import ينفذ الجسم الأصلي بلا تغيير.
- private-prop-identity-run.py يضم `UNIT_PUBLICATION_WAIT_COUNTS kind count` إلى allowlist. بدأ build ثم restart أصلي تحت opt-in publication serialization، باسم `campaign-work61-callback-waits`؛ النتيجة معلقة.
- الحدود: هذا يرصد guest wait imports المحددة داخل callbacks فقط؛ لا المضيف المباشر أو locks غير المستوردة أو waits الأخرى. depth/kind مناسب لمسار الرصد الحالي، ولا يثبت تعميم جميع حالات التداخل/الاستثناءات. لا تعتبر counts صفرًا برهانًا عامًا ضد deadlock.
- التالي فحص المخرجات، وتوسيع تغطية الانتظار بناءً على مصدر SDK ثم اختيار نمط دمج لا ينتظر JNI/network داخل lease. لا APK هاتفين حتى توجد تجربة مدمجة مفيدة، وسجلاته التلقائية تبقى مطلوبة.
